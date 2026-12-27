#include "ee_hw.h"
#include "core/system/mixer.h"

extern "C" int disableInterrupts();

namespace pdispu2 {

extern short sineTable[4096 + 1024];
extern int mixerActive;
void stopAllVoices();
void VoiceHandle::release() {
    int enabled = disableInterrupts();
    Voice *voice = get();
    if (voice) {
        voice->owner = 0;
        index = -1;
    }
    if (enabled) ee_ei();
}

void VoiceHandle::stop() {
    int enabled = disableInterrupts();
    Voice *voice = get();
    if (voice) {
        voice->keyOn = 0;
        voice->keyOff = 1;
        voice->stopRequest = 1;
    }
    if (enabled) ee_ei();
}

void VoiceHandle::setPitch(int pitch) {
    int enabled = disableInterrupts();
    Voice *voice = get();
    if (voice) {
        voice->changes |= 1;
        voice->pitch = pitch;
    }
    if (enabled) ee_ei();
}

void VoiceHandle::setPriority(int priority) {
    int enabled = disableInterrupts();
    Voice *voice = get();
    if (voice) voice->priority = priority;
    if (enabled) ee_ei();
}

void VoiceHandle::setVolume(const StereoVolume *volume) {
    int enabled = disableInterrupts();
    Voice *voice = get();
    if (voice) {
        voice->changes |= 2;
        voice->volume = *volume;
    }
    if (enabled) ee_ei();
}

Voice *VoiceHandle::get() {
    if (index >= 0) {
        Voice *voice = &mixer.voices[index];
        if (voice->owner == this) return voice;
    }
    return 0;
}

void Sound::updatePitch(int index, int rpm, int smooth) {
    SamplePitch *sample = &samples[handles[index].sample];
    unsigned value = ((sample->pitch * rpm / sample->center) * pitch) >> 12;
    if (!value) value = 1;
    if (smooth) {
        unsigned old = (handles + index)->pitch;
        if (value > old * 2) value = old * 2;
        else if (value < old / 2) value = old / 2;
    }
    handles[index].pitch = value;
}

// Moves a level toward its target by at most a quarter of full scale.
#define LIMIT_STEP(target, current)                                    \
    {                                                                  \
        int negative = 0;                                              \
        if (target < 0) {                                              \
            negative = 1;                                              \
            target = -target;                                          \
        }                                                              \
        if (current < 0) current = -current;                           \
        if (target > current + 0x1000) target = current + 0x1000;      \
        else if (target < current - 0x1000) target = current - 0x1000; \
        if (negative) target = -target;                                \
    }

// Neighbouring samples overlap in engine speed; the pair crossfades at equal power.
void Sound::updateVolume(int index, int rpm, int smooth) {
    SamplePitch *sample = &samples[handles[index].sample];
    int neighbour = handles[(index + 1) & 1].sample;
    int level = 0x4000;
    if (neighbour >= 0) {
        SamplePitch *other = &samples[neighbour];
        if (rpm < sample->low)
            level = ((rpm - other->high) << 14) / (sample->low - other->high);
        else if (rpm > sample->high)
            level = ((other->low - rpm) << 14) / (other->low - sample->high);
    }
    if (level < 0) level = 0;
    level = (sineTable[(unsigned)level >> 4 & 0xfff] * 0x3fff) >> 12;
    level = (level * sample->volume) >> 14;
    int newLeft = (balance.left * level) >> 14;
    int newRight = (balance.right * level) >> 14;
    if (smooth) {
        int oldLeft = handles[index].volume.left;
        int oldRight = handles[index].volume.right;
        LIMIT_STEP(newLeft, oldLeft)
        LIMIT_STEP(newRight, oldRight)
    }
    handles[index].volume.left = newLeft;
    handles[index].volume.right = newRight;
}

#undef LIMIT_STEP

// Picks the pitch entry nearest the current RPM, or the two neighbours it falls between,
// and keeps each on the voice that already plays it.
void Sound::update() {
    int speed = rpm;
    if (speed < 200) speed = 200;
    SamplePitch *previous = 0;
    SamplePitch *sample = samples;
    int count = sampleCount;
    int i;
    for (i = 0; i < count; ++i, ++sample) {
        if (speed >= sample->low && speed <= sample->high) {
            handles[0].sample = i;
            handles[1].sample = -1;
            break;
        }
        if (previous && speed > previous->high && speed < sample->low) {
            handles[0].sample = i - 1;
            handles[1].sample = i;
            break;
        }
        previous = sample;
    }
    if (handles[0].sample == handles[1].previous || handles[1].sample == handles[0].previous) {
        signed char other = handles[0].sample;
        handles[0].sample = handles[1].sample;
        handles[1].sample = other;
    }
    for (i = 0; i < 2; ++i) {
        if (handles[i].sample == handles[i].previous) {
            if (handles[i].index >= 0) {
                if (handles[i].sample >= 0) {
                    updatePitch(i, speed, 1);
                    updateVolume(i, speed, 1);
                    handles[i].setPitch(handles[i].pitch);
                    handles[i].setVolume(&handles[i].volume);
                }
                continue;
            }
        } else if (handles[i].index >= 0) {
            handles[i].stop();
            handles[i].release();
        }
        if (handles[i].sample >= 0) {
            updatePitch(i, speed, 0);
            updateVolume(i, speed, 0);
            handles[i].address = samples[handles[i].sample].address >> 3;
            VoiceParams params;
            params.volumeWord = handles[i].volumeWord;
            params.pitch = handles[i].pitch;
            params.address = handles[i].address;
            params.envelopeWord = 0x3000f; // attack 15, release 3
            params.sample = 0;
            params.priority = priority;
            params.flags = 1;
            handles[i].start(&params);
        }
        handles[i].previous = handles[i].sample;
    }
}

void Sound::init(EngineBank *bank, int layer, unsigned char value) {
    priority = value;
    sampleCount = bank->layers[layer].count;
    samples = bank->layers[layer].samples;
    pitch = 0x1000;
    balance.right = balance.left = 0x3fff;
    volume = 0x4000;
    for (int i = 0; i < 2; ++i) {
        handles[i].index = -1;
        handles[i].sample = -1;
        handles[i].previous = -1;
    }
}

void Sound::stop() {
    for (int i = 0; i < 2; ++i) {
        if (handles[i].index >= 0) {
            handles[i].stop();
            handles[i].release();
        }
    }
}

void Sound::setPriority(unsigned char value) {
    priority = value;
    for (int i = 0; i < 2; ++i) {
        if (handles[i].index >= 0) handles[i].setPriority(value);
    }
}

extern "C" EngineBank *relocateAlternateBank(void *data, unsigned spuAddress) {
    EngineBank *bank = (EngineBank *)data;
    if (bank->magic != 0x4e474e45) return 0; // ENGN
    unsigned delta = (unsigned int)bank - bank->base;
    bank->base = (unsigned int)bank;
    bank->params += delta;
    int i;
    for (i = 0; i < 2; ++i) {
        if (bank->layers[i].samples)
            *(unsigned int *)&bank->layers[i].samples += delta;
    }
    if (spuAddress) {
        unsigned shift = spuAddress - bank->spuBase;
        bank->spuBase = spuAddress;
        for (i = 0; i < 2; ++i) {
            SamplePitch *sample = bank->layers[i].samples;
            for (unsigned j = 0; j < bank->layers[i].count; ++j, ++sample)
                sample->address += shift;
        }
    }
    return bank;
}

void stopMixer() {
    if (!mixerActive) return;
    mixerActive = 0;
    stopAllVoices();
    if (mixer.reverb) setMixerReverb(0);
}



// One octave above 0x4000 in 384 equal steps, 32 to a semitone.
extern const unsigned short pitchTable[384] = {
    16384, 16414, 16443, 16473, 16503, 16533, 16562, 16592, 16622, 16652, 16682, 16713,
    16743, 16773, 16803, 16834, 16864, 16895, 16925, 16956, 16986, 17017, 17048, 17079,
    17109, 17140, 17171, 17202, 17233, 17264, 17296, 17327, 17358, 17390, 17421, 17452,
    17484, 17516, 17547, 17579, 17611, 17643, 17674, 17706, 17738, 17770, 17802, 17835,
    17867, 17899, 17931, 17964, 17996, 18029, 18061, 18094, 18127, 18160, 18192, 18225,
    18258, 18291, 18324, 18357, 18390, 18424, 18457, 18490, 18524, 18557, 18591, 18624,
    18658, 18692, 18725, 18759, 18793, 18827, 18861, 18895, 18929, 18963, 18998, 19032,
    19066, 19101, 19135, 19170, 19205, 19239, 19274, 19309, 19344, 19379, 19414, 19449,
    19484, 19519, 19554, 19590, 19625, 19661, 19696, 19732, 19767, 19803, 19839, 19875,
    19911, 19947, 19983, 20019, 20055, 20091, 20127, 20164, 20200, 20237, 20273, 20310,
    20347, 20383, 20420, 20457, 20494, 20531, 20568, 20605, 20643, 20680, 20717, 20755,
    20792, 20830, 20867, 20905, 20943, 20981, 21019, 21057, 21095, 21133, 21171, 21209,
    21247, 21286, 21324, 21363, 21401, 21440, 21479, 21518, 21556, 21595, 21634, 21674,
    21713, 21752, 21791, 21831, 21870, 21910, 21949, 21989, 22028, 22068, 22108, 22148,
    22188, 22228, 22268, 22309, 22349, 22389, 22430, 22470, 22511, 22552, 22592, 22633,
    22674, 22715, 22756, 22797, 22838, 22880, 22921, 22962, 23004, 23045, 23087, 23129,
    23170, 23212, 23254, 23296, 23338, 23381, 23423, 23465, 23507, 23550, 23593, 23635,
    23678, 23721, 23763, 23806, 23849, 23893, 23936, 23979, 24022, 24066, 24109, 24153,
    24196, 24240, 24284, 24328, 24372, 24416, 24460, 24504, 24548, 24593, 24637, 24682,
    24726, 24771, 24816, 24860, 24905, 24950, 24995, 25041, 25086, 25131, 25177, 25222,
    25268, 25313, 25359, 25405, 25451, 25497, 25543, 25589, 25635, 25681, 25728, 25774,
    25821, 25868, 25914, 25961, 26008, 26055, 26102, 26149, 26196, 26244, 26291, 26339,
    26386, 26434, 26482, 26530, 26577, 26625, 26674, 26722, 26770, 26818, 26867, 26915,
    26964, 27013, 27062, 27110, 27159, 27209, 27258, 27307, 27356, 27406, 27455, 27505,
    27554, 27604, 27654, 27704, 27754, 27804, 27855, 27905, 27955, 28006, 28056, 28107,
    28158, 28209, 28260, 28311, 28362, 28413, 28464, 28516, 28567, 28619, 28671, 28723,
    28774, 28826, 28879, 28931, 28983, 29035, 29088, 29140, 29193, 29246, 29299, 29351,
    29405, 29458, 29511, 29564, 29618, 29671, 29725, 29778, 29832, 29886, 29940, 29994,
    30048, 30103, 30157, 30212, 30266, 30321, 30376, 30430, 30485, 30541, 30596, 30651,
    30706, 30762, 30817, 30873, 30929, 30985, 31041, 31097, 31153, 31209, 31266, 31322,
    31379, 31435, 31492, 31549, 31606, 31663, 31720, 31778, 31835, 31893, 31950, 32008,
    32066, 32124, 32182, 32240, 32298, 32357, 32415, 32474, 32532, 32591, 32650, 32709,
};

} // namespace pdispu2
