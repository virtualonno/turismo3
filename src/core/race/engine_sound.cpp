#include "core/graphics/flare.h"
#include "core/graphics/scene_light.h"
#include "core/race/r5900_math.h"
#include "core/graphics/ee_math.h"
#include "core/system/pdistd_print_format.h"
#include "core/menu/records_menu_arg.h"
#include "gt3/edition.h"
#include <string.h>
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#include "game/EngineSound.h"

float engineGain = 1.0f;
float engineVolume = 1.0f;
int engineMuted = 0;

const char *exhaustBankNames[] = {
    "normal0", "normal1", "normal2", "normal3", "turbo0", "turbo1", "turbo2", "turbo3",
};

void playInstrumentVoice(InstrumentVoice *voice, float left, float right, int priority, float rate);
extern void setVoiceLevel(void *voice, float gain, int pan, int channel);
typedef void (*InstrumentCallback)(GTSOUNDINSTRUMENT *, void *);
extern "C" void queueModelRead(const char *, void *, int, InstrumentCallback, GTSOUNDINSTRUMENT *, int);
extern "C" void loadAlternate__17GTSOUNDINSTRUMENTPv(GTSOUNDINSTRUMENT *, void *);

namespace gameAudio {
InstrumentTone *instrumentTone(int index, int part);
}

// Where a sound sits around the listener, on a circle seen from above. A
// speaker's phase flips as the source passes through front, back or the sides.
struct EffectPanner {
    signed char mirrorLeft, mirrorRight;
    float side, height, front, distance;

    void reset();
    float locate(const SceneVector &position);
    void pan(float *left, float *right) const;
    void play(int effect, float gain, float scale, float left, float right);
};

struct InstrumentChannelPair : pdispu2::Sound {
    InstrumentChannelPair();
};

struct CarSoundChannel {
    EffectPanner panner;
    InstrumentChannelPair playback;
    EngineSound sound;
};

// One frame of a car's sound sources, relative to the listener.
struct CarSoundInput {
    int reserved;
    struct Source {
        SceneVector position;
        float reserved;
        float volume;
    } body;
    struct Channel : Source {
        float pitch, rpm;
    } channels[3];
    struct Effect : Source {
        float pitch;
    } effects[32];
    float oneShots[4];
};

struct CarSound {
    EffectPanner master;
    CarSoundChannel channels[3];
    struct Effect {
        EffectPanner panner;
        InstrumentVoice voice;
    } effects[32];
    int effectCount;
    unsigned baseAddress;
    char enginePath[32], exhaustPath[32];
    int playing;

    CarSound();
    ~CarSound();
    void start();
    void stop();
    void update(const CarSoundInput *input);
    void updateChannel(int index, const CarSoundInput *input);
    void updateEffect(int index, const CarSoundInput *input);
};

struct EngineSoundBank : CarSound {
    void reserveSamples();
};

static inline gt2k_game::SoundConfig *soundOptions() {
    return &gt2k_game::getGameStatus()->soundConfig;
}

static inline int limitPriority(int priority) {
    return priority < 256 ? priority : 255;
}

// The priority number counts up from zero as an effect grows quieter.
static inline int fadePriority(float level) {
    if (level >= 1.0f) return 0;
    return limitPriority((int)((1.0f - level) * 255.0f));
}

static inline int limitVolume(int volume) {
    if (volume > 16383) return 16383;
    if (volume < -16384) return -16384;
    return volume;
}

static inline int toneVolume(float level, const InstrumentTone *tone) {
    int volume = limitVolume((int)(level * 16384.0f));
    return limitVolume(volume * tone->volume >> 14);
}

static inline float limitGain(float gain) {
    return gain < -1.0f ? -1.0f : gain > 1.0f ? 1.0f : gain;
}

static inline int limitPitch(int pitch) {
    if (pitch < 0) return 0;
    return pitch < 16384 ? pitch : 16383;
}

// Returns the volume for the distance, which reaches one at 32 units.
inline float EffectPanner::locate(const SceneVector &position) {
    float x = position.x, y = position.y, z = position.z;
    float length = EeMath::sqrt(x * x + z * z);
    if (length < 0.25f) {
        z = z - 0.25f + length;
        length = EeMath::sqrt(x * x + z * z);
    }
    side = x / length;
    height = y;
    front = z / length;
    float volume = 32.0f / length;
    distance = length;
    bool flipLeft = mirrorLeft != 0, flipRight = mirrorRight != 0;
    if (front < 0.0f) {
        if (side >= 0.0f) flipLeft = flipRight;
        else flipRight = flipLeft;
    } else {
        if (side >= 0.0f) flipLeft = !flipRight;
        else flipRight = !flipLeft;
    }
    mirrorLeft = flipLeft;
    mirrorRight = flipRight;
    return volume;
}

// Constant-power panning between the two speakers.
inline void EffectPanner::pan(float *left, float *right) const {
    float angle = (side + 1.0f) * 0.7853982f;
    if (angle < 0.0f) angle = 0.0f;
    else if (angle >= 1.5707964f) angle = 1.5707964f;
    float r = raceCosine(angle);
    float l = raceSine(angle);
    if (mirrorLeft) l = -l;
    *left = l;
    if (mirrorRight) r = -r;
    *right = r;
}

EngineSound::EngineSound() {
    fixed = 1;
    buffer = samples.bytes;
    capacity = sizeof(samples);
    next = 0;
}

EngineSound::~EngineSound() {}

void EngineSound::onLoaded() {
    GTSOUNDINSTRUMENT *following = next;
    if (following) {
        unsigned remaining = following->limit;
        following->address = address + sampleSize;
        following->limit = remaining - sampleSize;
    }
}

#if GT3_ENGINE_SOUND_SAMPLE_COPY
EngineSound &EngineSound::operator=(const GTSOUNDINSTRUMENT &source) {
    memcpy(samples.bytes, source.buffer, source.size);
    return *this;
}

EngineSound &EngineSound::operator=(const EngineSound &source) {
    samples = source.samples;
    return *this;
}
#endif

void exchangeRaceBgmInstrumentAddress(void) {
    setNextInstrumentBuffer(0, 0);
    GTSOUNDINSTRUMENT::exchangeAddress(0xac000);
}

void EffectPanner::reset() {
    mirrorLeft = 0;
    mirrorRight = 0;
    side = height = front = distance = 0.0f;
}

void selectEngineGain(int replay) {
    float gain;
    if (replay ? soundOptions()->replaySeEnabled
               : soundOptions()->raceSeEnabled) {
        gain = 1.0f;
    } else {
        gain = 0.0f;
    }
    engineGain = gain;
}

CarSound::CarSound() {
    effects[1].voice.bind(gameAudio::instrumentTone(32, 0));
    effects[0].voice.bind(gameAudio::instrumentTone(33, 0));
    effects[2].voice.bind(gameAudio::instrumentTone(23, 0));
    effects[3].voice.bind(gameAudio::instrumentTone(14, 0));
    int index = 4;
    for (int wheel = 0; wheel < 4; ++wheel, index += 7) {
        effects[index].voice.bind(gameAudio::instrumentTone(26, 0));
        effects[index + 1].voice.bind(gameAudio::instrumentTone(29, 0));
        effects[index + 2].voice.bind(gameAudio::instrumentTone(25, 0));
        effects[index + 3].voice.bind(gameAudio::instrumentTone(31, 0));
        effects[index + 4].voice.bind(gameAudio::instrumentTone(26, 0));
        effects[index + 5].voice.bind(gameAudio::instrumentTone(28, 0));
        effects[index + 6].voice.bind(gameAudio::instrumentTone(30, 0));
    }
    playing = 0;
}

CarSound::~CarSound() {}

void EngineSoundBank::reserveSamples() {
    baseAddress = GTSOUNDINSTRUMENT::nextAddress;
    GTSOUNDINSTRUMENT::exchangeAddress(baseAddress + 0x25800);
}

void configureEngineSoundBank(EngineSoundBank *bank, int number, int exhaust) {
    EngineSound *engine = &bank->channels[0].sound;
    EngineSound *pipe = &bank->channels[1].sound;
    unsigned address = bank->baseAddress;
    engine->address = address;
    engine->limit = 0x25800;
    pipe->address = address;
    pipe->limit = 0x25800;
    engine->next = pipe;
    pdistd::sprintf(bank->enginePath, "sound/engine/%05d", number);
    queueModelRead(bank->enginePath, 0, 0, loadAlternate__17GTSOUNDINSTRUMENTPv, engine, 1);
    pdistd::sprintf(bank->exhaustPath, "sound/%s/%05d", exhaustBankNames[exhaust], number);
    queueModelRead(bank->exhaustPath, 0, 0, loadAlternate__17GTSOUNDINSTRUMENTPv, pipe, 1);
    // Japan copies the instrument descriptor; later releases copy its sample data instead.
#if GT3_ENGINE_SOUND_SAMPLE_COPY
    bank->channels[2].sound = gameAudio::engineInstruments[0];
#else
    (GTSOUNDINSTRUMENT &)bank->channels[2].sound = gameAudio::engineInstruments[0];
#endif
}

static inline pdispu2::EngineBank *engineSoundBank(EngineSound *sound) {
    return (pdispu2::EngineBank *)sound->buffer;
}

void CarSound::start() {
    if (playing) return;
    playing = 1;
    int i;
    for (i = 0; i < 3; ++i) {
        channels[i].panner.reset();
        channels[i].playback.init(engineSoundBank(&channels[i].sound), 0, 0);
    }
    for (i = 0; i < 32; ++i) effects[i].panner.reset();
    effectCount = 0;
}

extern const int oneShotEffects[4] = { 13, 15, 16, 17 };

void CarSound::update(const CarSoundInput *input) {
    int i;
    for (i = 0; i < 3; ++i) updateChannel(i, input);
    for (i = 0; i < 32; ++i) updateEffect(i, input);
    float left, right;
    float scale = master.locate(input->body.position);
    master.pan(&left, &right);
    for (i = 0; i < 4; ++i) {
        float gain = input->oneShots[i];
        bool audible = gain >= 1.0f / 16384.0f;
        float l = left, r = right;
        switch (i) {
        case 1:
        case 2:
        case 3:
            l = __builtin_fabsf(l);
            r = __builtin_fabsf(r);
            l = r = eeMaxf(l, r);
            break;
        }
        if (audible) master.play(oneShotEffects[i], gain, scale, l, r);
    }
}

void EffectPanner::play(int effect, float gain, float scale, float left, float right) {
    gain = gain * scale * (engineGain * engineVolume);
    if (gain == 0.0f) return;

    InstrumentTone *tone = gameAudio::instrumentTone(effect, 0);
    int priority = limitPriority(fadePriority(gain < 0.0f ? -gain : gain));
    pdispu2::VoiceParams params;
    params.volume.left = toneVolume(gain * left, tone);
    params.volume.right = toneVolume(gain * right, tone);
    params.pitch = pdispu2::notePitch(tone->lowNote << 8, tone->root);
    params.sample = tone->sample;
    params.envelope = tone->envelope;
    params.address = tone->address;
    params.priority = priority;
    params.flags = tone->flags;
    // The EE start routine accepts a null handle for a one-shot voice.
    ((pdispu2::VoiceHandle *)0)->start(&params);
}

void CarSound::stop() {
    if (!playing) return;
    playing = 0;
    for (int i = 0; i < 3; ++i) channels[i].playback.stop();
    for (int i = 0; i < 32; ++i) effects[i].voice.stop(1);
}

void CarSound::updateChannel(int index, const CarSoundInput *input) {
    const CarSoundInput::Channel *source = &input->channels[index];
    CarSoundChannel *channel = &channels[index];
    pdispu2::Sound *sound = &channel->playback;
    float left, right;
    float scale = channel->panner.locate(source->position);
    channel->panner.pan(&left, &right);
    float gain = limitGain(scale * input->body.volume);
    float level = engineGain * engineVolume;
    gain = gain * source->volume * level;
    int priority = limitPriority(fadePriority(gain < 0.0f ? -gain : gain));
    sound->balance.left = limitVolume((int)(left * gain * 16384.0f));
    sound->balance.right = limitVolume((int)(right * gain * 16384.0f));
    sound->pitch = limitPitch((int)(source->pitch * 4096.0f));
    sound->rpm = (int)source->rpm;
    sound->setPriority(priority);
    sound->update();
}

void CarSound::updateEffect(int index, const CarSoundInput *input) {
    const CarSoundInput::Effect *source = &input->effects[index];
    Effect *effect = &effects[index];
    InstrumentVoice *voice = &effect->voice;
    float left, right;
    float scale = effect->panner.locate(source->position);
    effect->panner.pan(&left, &right);
    float gain = limitGain(scale * input->body.volume);
    float level = engineGain * engineVolume;
    gain = gain * source->volume * level;
    int priority = limitPriority(fadePriority(gain < 0.0f ? -gain : gain));
    left *= gain;
    right *= gain;
    playInstrumentVoice(voice, left, right, priority, source->pitch);
}

void updateEngineVoice(void *voice) {
    if (!engineMuted)
        setVoiceLevel(voice, engineGain * engineVolume, 64, -1);
}

void EngineSound::setNext(GTSOUNDINSTRUMENT *instrument) {
    next = instrument;
}
