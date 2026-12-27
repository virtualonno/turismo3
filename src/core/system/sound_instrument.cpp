#pragma implementation "sound_instrument.h"
#include "gt3/edition.h"
#include "core/system/sound_instrument.h"
#include "core/system/pdistd_heap.h"
#include "core/system/mixer.h"
#include <string.h>

static inline int clampVolume(int level) {
    int result = 16383;
    if (level < 16384) {
        result = level;
        if (result < -16384) result = -16384;
    }
    return result;
}

extern "C" pdispu2::EngineBank *relocateAlternateBank(void *, unsigned);
extern "C" void *readInstrumentFile(const char *path, unsigned sampleAddress, void *memory, int capacity);

namespace gameAudio {
float instrumentGain = 1.0f;
}

unsigned GTSOUNDINSTRUMENT::nextAddress = 0x5040;
unsigned char *nextInstrumentBuffer = 0;
unsigned instrumentBytesLeft = 0;

InstrumentTone *soundInstrumentToneAt(unsigned int instrument, unsigned int tone);

namespace gameAudio {

void playTone(InstrumentTone *tone, int pan, float gain, int priority) {
    int level = (int)(gain * instrumentGain * 16384.0f);
    if (!gain) return;
    pdispu2::VoiceParams params;
    level = (level * tone->volume) >> 14;
    if (level > 16383) level = 16383;
    else if (level < -16384) level = -16384;
    params.volume.pan(level, pan);
    params.pitch = pdispu2::notePitch(tone->lowNote << 8, tone->root);
    params.sample = tone->sample;
    params.envelope = tone->envelope;
    params.address = tone->address;
    params.priority = priority < 0 ? tone->priority : priority;
    params.flags = tone->flags;
    // The EE start routine accepts a null handle for a one-shot voice.
    ((pdispu2::VoiceHandle *)0)->start(&params);
}

} // namespace gameAudio

InstrumentVoice::InstrumentVoice() { channel.index = -1; }

void InstrumentVoice::bind(InstrumentTone *source) {
    tone = source;
    channel.index = -1;
}

void playInstrumentVoice(InstrumentVoice *voice, float left, float right, int priority, float rate) {
    int l = (int)(left * gameAudio::instrumentGain * 16384.0f);
    int r = (int)(right * gameAudio::instrumentGain * 16384.0f);
    l = (voice->tone->volume * l) >> 14;
    r = (voice->tone->volume * r) >> 14;
    if (!(l | r)) {
        voice->stop(0);
        return;
    }
    pdispu2::VoiceParams params;
    params.volume.left = clampVolume(l);
    params.volume.right = clampVolume(r);
    int scale = (int)(rate * 4096.0f);
    int pitch = (pdispu2::notePitch(voice->tone->lowNote << 8, voice->tone->root) * scale) >> 12;
    if (voice->channel.index >= 0) {
        if (priority >= 0) voice->channel.setPriority(priority);
        voice->channel.setPitch(pitch);
        voice->channel.setVolume(&params.volume);
    } else {
        params.pitch = pitch;
        params.sample = voice->tone->sample;
        __builtin_memcpy(&params.envelope, &voice->tone->envelope, sizeof(params.envelope));
        params.address = voice->tone->address;
        params.priority = priority < 0 ? voice->tone->priority : priority;
        params.flags = voice->tone->flags;
        voice->channel.start(&params);
    }
}

void InstrumentVoice::stop(int immediate) {
    if (immediate) {
        pdispu2::VoiceParams params;
        params.volume.left = 0;
        params.volume.right = 0;
        channel.setVolume(&params.volume);
    }
    channel.stop();
    channel.release();
}

InstrumentVoice &InstrumentVoice::operator=(const InstrumentVoice &other) {
    stop(0);
    tone = other.tone;
    channel.index = -1;
    return *this;
}

GTSOUNDINSTRUMENT::GTSOUNDINSTRUMENT()
    : fixed(0), buffer(0), size(0), capacity(0), address(0), sampleSize(0), limit(0) {}

GTSOUNDINSTRUMENT::~GTSOUNDINSTRUMENT() {}

void GTSOUNDINSTRUMENT::configure(unsigned char *data, unsigned bytes, unsigned base, unsigned end) {
    fixed = 1;
    buffer = data;
    capacity = bytes;
    address = base;
    limit = end;
}

unsigned GTSOUNDINSTRUMENT::sampleAddress() const {
    return fixed ? address : nextAddress;
}

void GTSOUNDINSTRUMENT::unpack(void *data, int mode) {
    pdispu2::InstrumentBank *bank = (pdispu2::InstrumentBank *)data;
    unsigned bytes, samples;
    if (mode == 0) {
        bank->relocate(address);
        bytes = bank->size;
        samples = bank->sampleSize;
        memcpy(buffer, data, bytes);
        ((pdispu2::InstrumentBank *)buffer)->relocate(address);
    } else {
        relocateAlternateBank(data, address);
        bytes = bank->size;
        samples = bank->sampleSize;
        memcpy(buffer, data, bytes);
        relocateAlternateBank(buffer, address);
    }
    size = bytes;
    sampleSize = samples;
    pdistd::free(data);
    onLoaded();
}

void GTSOUNDINSTRUMENT::onLoaded() {}

void GTSOUNDINSTRUMENT::load(void *data, int mode) {
    if (fixed) {
        unpack(data, mode);
    } else {
        buffer = nextInstrumentBuffer;
        capacity = instrumentBytesLeft;
        address = nextAddress;
        limit = 0;
        unpack(data, mode);
        nextInstrumentBuffer = buffer + size;
        instrumentBytesLeft -= size;
        nextAddress += sampleSize;
    }
}

void loadInstrumentFile(GTSOUNDINSTRUMENT *instrument, const char *path, int mode) {
    void *data = readInstrumentFile(path, instrument->sampleAddress(), 0, 0);
    instrument->load(data, mode);
}

InstrumentTone *soundInstrumentToneAt(unsigned int instrument, unsigned int tone) {
    return (InstrumentTone *)((pdispu2::InstrumentBank *)((GTSOUNDINSTRUMENT *)instrument)->buffer)->tones + tone;
}

namespace gameAudio {

void playInstrument(GTSOUNDINSTRUMENT *instrument, unsigned tone, int channel, float gain, int mode) {
    playTone(soundInstrumentToneAt((unsigned)instrument, tone), channel, gain, mode);
}

}

unsigned GTSOUNDINSTRUMENT::exchangeAddress(unsigned base) {
    unsigned old = nextAddress;
    nextAddress = base;
    return old;
}

void setNextInstrumentBuffer(unsigned int param_0, unsigned int param_1) {
    nextInstrumentBuffer = (unsigned char *)param_0;
    instrumentBytesLeft = param_1;
    return;
}

void GTSOUNDINSTRUMENT::loadBank(void *data) {
    load(data, 0);
}

void GTSOUNDINSTRUMENT::loadAlternate(void *data) {
    load(data, 1);
}

extern "C" pdispu2::Sound *constructInstrumentChannelPair(pdispu2::Sound *sound) __asm__("__21InstrumentChannelPair");
extern "C" pdispu2::Sound *constructInstrumentChannelPair(pdispu2::Sound *sound) {
    sound->handles[0].index = -1;
    sound->handles[1].index = -1;
    return sound;
}

pdispu2::Sound *copyInstrumentSound(pdispu2::Sound *dst, const pdispu2::Sound *src) {
    dst->stop();
    *dst = *src;
    dst->handles[1].index = dst->handles[0].index = -1;
    return dst;
}

unsigned GTSOUNDINSTRUMENT::currentAddress() {
    return nextAddress;
}

unsigned int soundInstrumentSize(unsigned int instrument) {
    return ((GTSOUNDINSTRUMENT *)instrument)->size;
}

unsigned char *soundInstrumentBufferA(unsigned int instrument) {
    return ((GTSOUNDINSTRUMENT *)instrument)->buffer;
}

#if GT3_ENGINE_SOUND_SAMPLE_COPY
unsigned char *soundInstrumentBufferB(unsigned int instrument) {
    return ((GTSOUNDINSTRUMENT *)instrument)->buffer;
}
#endif

unsigned char *soundInstrumentBufferC(unsigned int instrument) {
    return ((GTSOUNDINSTRUMENT *)instrument)->buffer;
}

void setSoundInstrumentLimit(unsigned int instrument, unsigned int limit) {
    ((GTSOUNDINSTRUMENT *)instrument)->limit = limit;
}

unsigned int soundInstrumentAddress(unsigned int instrument) {
    return ((GTSOUNDINSTRUMENT *)instrument)->address;
}

void setSoundInstrumentAddress(unsigned int instrument, unsigned int address) {
    ((GTSOUNDINSTRUMENT *)instrument)->address = address;
}
