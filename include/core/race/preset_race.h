#ifndef CORE_RACE_PRESET_RACE_H
#define CORE_RACE_PRESET_RACE_H

#include "core/race/race_entry.h"

struct PresetEntry {
    unsigned char links[32];
    EntryCarSpec spec;
};

struct PresetGrid {
    int count, capacity;
    PresetEntry **cars;
};

// The part of a race that choosing its cars and their colours works on.
struct PresetRace {
    int settings[6];
    PresetGrid *grid;
};

void assignGridColors(PresetRace *race, unsigned int *seed);

#endif
