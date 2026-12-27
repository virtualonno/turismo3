#ifndef CORE_RACE_GRID_ENTRY_H
#define CORE_RACE_GRID_ENTRY_H

#include "core/race/engine_condition.h"

/* A car on the starting grid, as the conductor and the car setup read it. */
struct GridEntry {
    unsigned char reserved[0x20];
    unsigned char equipment[0x20dc - 0x20]; /* starts with the car's CarEquipments */
    unsigned int database;
    int gridPosition;
    unsigned char pad20e4[8];
    int assistLevel;
    int stabilityAssist;
    int tractionAssist;
    unsigned char pad20f8[12];
    EngineCondition condition;
};

#endif
