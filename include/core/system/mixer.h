#ifndef CORE_SYSTEM_MIXER_H
#define CORE_SYSTEM_MIXER_H

namespace pdispu2 {
struct StereoVolume {
    short left, right;
    void pan(int volume, int position);
} __attribute__((aligned(4)));

struct Envelope {
    unsigned short attack, release;
} __attribute__((aligned(4)));

struct VoiceParams {
    union {
        StereoVolume volume;
        unsigned volumeWord;
    };
    unsigned short pitch;
    unsigned int address;
    union {
        Envelope envelope;
        unsigned envelopeWord;
    };
    unsigned short sample;
    unsigned char priority, flags;
};

struct Voice;

struct VoiceHandle {
    signed char index;

    void stop();
    Voice *get();
    void release();
    void setPriority(int priority);
    void setPitch(int pitch);
    void setVolume(const StereoVolume *volume);
    void start(const VoiceParams *params);
};

struct Voice {
    unsigned char state, stopRequest, reserved, priority;
    unsigned char changePad, changes, keyOn, keyOff;
    StereoVolume volume;
    unsigned short pitch;
    unsigned address;
    Envelope envelope;
    VoiceHandle *owner;
    unsigned elapsed, step, position;
    unsigned char noise;
};

struct Mixer {
    unsigned char lastVoice, reverb, reserved[2];
    unsigned short rate, rateScale;
    Voice voices[46];
};

extern Mixer mixer;

struct SamplePitch {
    short center, low, high, volume;
    unsigned pitch, address;
};

struct EngineLayer {
    unsigned count;
    SamplePitch *samples;
};

struct EngineBank {
    unsigned magic, base, size, spuBase, sampleSize, params;
    EngineLayer layers[2];
};

struct SoundVoice : VoiceHandle {
    signed char sample, previous;
    unsigned char reserved;
    union {
        StereoVolume volume;
        unsigned volumeWord;
    };
    unsigned short pitch;
    unsigned address;
};

struct Sound {
    SamplePitch *samples;
    unsigned char sampleCount, priority;
    unsigned short volume, rpm;
    short pitch;
    union {
        StereoVolume balance;
        unsigned balanceWord;
    };
    SoundVoice handles[2];

    void updatePitch(int index, int rpm, int smooth);
    void updateVolume(int index, int rpm, int smooth);
    void init(EngineBank *bank, int layer, unsigned char priority);
    void stop();
    void setPriority(unsigned char value);
    void update();
};

struct VolumeFade {
    unsigned short remaining;
    short step;
    short correction;
    short remainder;
    short duration;
    short error;

    void start(int current, int target, int milliseconds);
    int advance();
};

struct Tone {
    unsigned int address;
    unsigned short addressPad;
    short volume;
    unsigned short root, sample;
    unsigned char priority, pan, flags, flagsPad;
    unsigned char lowNote, highNote, bendDown, bendUp;
    Envelope envelope;
};

struct Program {
    unsigned char count, pan;
    short volume;
    unsigned char tones[1];
};

struct InstrumentBank {
    unsigned int magic;
    unsigned int base;
    unsigned int size;
    unsigned int spuBase;
    unsigned int sampleSize;
    unsigned int params;
    unsigned int sampleCount;
    Tone *tones;
    unsigned int instrumentCount;
    Program **programs;

    InstrumentBank *relocate(unsigned int spuAddress);
};

struct SequenceData {
    unsigned short volume, reserved;
    int tempo;
    const unsigned char *tracks[16];
};

struct SequenceFile {
    unsigned magic, base, count;
    SequenceData sequences[1];

    SequenceFile *relocate();
};

struct Track {
    const unsigned char *cursor;
    int delay;
    unsigned short volume, outputVolume;
    short bend;
    unsigned short reserved;
    unsigned char pan, program;
    signed char depth;
    const unsigned char *loopStart[4];
    unsigned char repeats[4];
};

struct Sequence {
    Sequence *next;
    unsigned short volume, outputVolume;
    int tempo, accumulator, tickRate, ticks;
    InstrumentBank *bank;
    VolumeFade fade;
    void fadeTo(unsigned short target, int milliseconds);
    Track tracks[16];

    void load(SequenceData *data, InstrumentBank *instruments);
    void playNote(Track *track, int note, int velocity, int duration);
    void advanceTracks();
    void prepend();
    void restart();
    void updateVolume();
    void unlink();
    void stop();
};

struct Channel {
    Sequence *owner;
    Track *track;
    Program *program;
    Tone *tone;
    int remaining;
    unsigned short volume;
    short bend;
    unsigned char note, velocity, pan;
    VoiceHandle voice;
};

struct Sequencer {
    Sequence *first;
    unsigned short rate, volume;
    unsigned char lastChannel, reserved[3];
    VolumeFade fade;
    Channel channels[47];
};

extern Sequencer sequencer;
int allocateVoice(int priority);
void startVoice(int index, const VoiceParams *params);
void startMixer();
void setMixerRate(int rate);
void initSequencer();
void setSequenceRate(int rate);
void setMixerReverb(int mode, ...);
void setReverbVolume(int left, int right);
void enableReverb(int enable);
unsigned short notePitch(int note, int root);

} // namespace pdispu2
#endif
