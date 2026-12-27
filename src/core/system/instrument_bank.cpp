#include "ee_hw.h"
#include "core/system/sound_instrument.h"
#include "core/system/database_io.h"
#include "core/system/pdistd_heap.h"
#include <string.h>

InstrumentTone *soundInstrumentToneAt(unsigned, unsigned);
extern "C" int disableInterrupts();

namespace gameAudio {

struct InstrumentRecord {
    const char *name;
    unsigned size;
};

struct InstrumentBank {
    unsigned header[2];
    InstrumentBank *base;
    unsigned count;
    InstrumentRecord entries[1];
    void relocate();
};

struct InstrumentIndex {
    const char *name;
    int entry;
};

GTSOUNDINSTRUMENT engineInstruments[1];
InstrumentBank *instrumentBank = 0;
InstrumentIndex instrumentIndices[] = {
    { "buy", 0 },       { "cancel", 0 },       { "car_wash", 0 }, { "cursor", 0 },
    { "disable", 0 },   { "next", 0 },         { "oil", 0 },      { "ok", 0 },
    { "param", 0 },     { "return", 0 },       { "select", 0 },   { "slide", 0 },
    { "wheel", 0 },     { "b_off", 0 },        { "body_noiz", 0 },
    { "clash", 0 },     { "clash2", 0 },       { "clash3", 0 },
    { "clash4", 0 },    { "clash5", 0 },       { "count_d", 0 },  { "count_s", 0 },
    { "heri", 0 },      { "in_car", 0 },       { "off_bound", 0 },
    { "off_roadnoiz", 0 }, { "off_skill", 0 }, { "on_bound", 0 },
    { "on_road", 0 },   { "on_skill", 0 },     { "rain_noiz", 0 },
    { "rumble", 0 },    { "turbine", 0 },      { "turbine2", 0 },
    { "air", 0 },       { "city", 0 },         { "crowds", 0 },
    { "sea", 0 },       { "tunnel", 0 },       { "tunnel2", 0 }
};

static GTSOUNDINSTRUMENT soundInstruments[3];

void InstrumentBank::relocate() {
    int delta = (char *)this - (char *)base;
    base = this;
    unsigned n = count;
    for (unsigned i = 0; i < n; ++i) {
        InstrumentRecord *record = entries + i;
        record->name += delta;
    }
}

void loadInstruments() {
    if (instrumentBank) return;
    static unsigned char instrumentBuffer[2048] __attribute__((aligned(64)));
    setNextInstrumentBuffer((unsigned)instrumentBuffer, sizeof(instrumentBuffer));
    GTSOUNDINSTRUMENT::exchangeAddress(0x1e0000);
    loadInstrumentFile(&soundInstruments[0], "sound/gt3sys.ins", 0);
    GTSOUNDINSTRUMENT::exchangeAddress(0x5040);
    loadInstrumentFile(&soundInstruments[1], "sound/gt3se01.ins", 0);
    loadInstrumentFile(&soundInstruments[2], "sound/gt3se02.ins", 0);
    loadInstrumentFile(&engineInstruments[0], "sound/rn_01.es", 1);
    InstrumentBank *bank = (InstrumentBank *)readDatabaseFile("sound/se.inf", 0, 0, 1, &databaseIoContext);
    bank->relocate();
    instrumentBank = bank;
    for (unsigned i = 0; i < bank->count; ++i) {
        const char *name = bank->entries[i].name;
        for (int j = 0; j < 40; ++j) {
            if (!strcmp(name, instrumentIndices[j].name)) {
                instrumentIndices[j].entry = i;
                break;
            }
        }
    }
}

void releaseInstruments() {
    if (instrumentBank) {
        pdistd::free(instrumentBank);
        instrumentBank = 0;
    }
}

unsigned instrumentSize(int index) {
    return instrumentBank->entries[instrumentIndices[index].entry].size;
}

InstrumentTone *instrumentTone(int index, int part) {
    unsigned code = instrumentSize(index);
    unsigned bank = code >> 24;
    unsigned first = code >> 12 & 4095;
    unsigned second = code & 4095;
    switch (part) {
    case 0:
    case 1:
    default:
        return soundInstrumentToneAt((unsigned)&soundInstruments[bank], first);
    case 2:
        return soundInstrumentToneAt((unsigned)&soundInstruments[bank], second);
    }
}

float changeInstrumentGain(float gain) {
    int enabled = disableInterrupts();
    float previous = instrumentGain;
    instrumentGain = gain;
    if (enabled) ee_ei();
    return previous;
}
}

void setVoiceLevel(void *voice, float gain, int pan, int channel) {
    using namespace gameAudio;
    unsigned code = instrumentSize((int)voice);
    GTSOUNDINSTRUMENT *bank = &soundInstruments[code >> 24];
    unsigned first = code >> 12 & 4095;
    unsigned second = code & 4095;
    if (first != second) playInstrument(bank, first, pan, gain, channel);
    else {
        playInstrument(bank, first, 0, gain, channel);
        playInstrument(bank, first, 127, gain, channel);
    }
}
