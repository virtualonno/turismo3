#ifndef CORE_SYSTEM_SOUND_INSTRUMENT_H
#define CORE_SYSTEM_SOUND_INSTRUMENT_H

#include "core/system/mixer.h"
#ifdef __GNUG__
#pragma interface
#endif

struct InstrumentTone : pdispu2::Tone {};

struct InstrumentVoice {
    InstrumentTone *tone;
    pdispu2::VoiceHandle channel;

    InstrumentVoice();
    InstrumentVoice &operator=(const InstrumentVoice &other);
    void stop(int immediate);
    void bind(InstrumentTone *);
};

struct GTSOUNDINSTRUMENT {
    int fixed;
    unsigned char *buffer;
    unsigned size, capacity, address, sampleSize, limit;
    static unsigned nextAddress;

    GTSOUNDINSTRUMENT();
    virtual ~GTSOUNDINSTRUMENT();
    virtual void onLoaded() __asm__("coreEmptyHookTen");
    void load(void *data, int mode);
    void loadBank(void *data);
    void loadAlternate(void *data);
    void unpack(void *data, int mode);
    void configure(unsigned char *, unsigned, unsigned, unsigned);
    unsigned sampleAddress() const;
    static unsigned exchangeAddress(unsigned);
    static unsigned currentAddress();
};

void setNextInstrumentBuffer(unsigned buffer, unsigned size);
void loadInstrumentFile(GTSOUNDINSTRUMENT *instrument, const char *path, int mode);
void setVoiceLevel(void *voice, float gain, int pan, int channel);

namespace gameAudio {
extern GTSOUNDINSTRUMENT engineInstruments[1];
extern float instrumentGain;
void playTone(InstrumentTone *tone, int pan, float gain, int priority);
void playInstrument(GTSOUNDINSTRUMENT *instrument, unsigned tone, int channel, float gain, int mode);
}

#endif
