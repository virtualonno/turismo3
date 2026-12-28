#ifndef CORE_HUD_DISPLAYED_RACE_H
#define CORE_HUD_DISPLAYED_RACE_H

#include "core/hud/race_display.h"
#include "core/race/dynamics_conductor.h"
#include "core/race/race_database.h"

extern const char *raceCategoryDescription(RaceDatabaseView *db, unsigned long key);

// The parts of a running race that its display reads.
struct DisplayedRaceRecord : RaceRecord {
    unsigned char recordBody[484 - sizeof(RaceRecord)];
    unsigned char endurance;

    int laps() const { return conditions[1]; }
};

struct DisplayedRace {
    unsigned char header[24];
    CarGridList *grid;
    unsigned char gridTail[40 - 28];
    RaceDatabaseView *database;
    unsigned long category;
    unsigned char state[92 - 56];
    int countdown;
    int countdownTail;
    int timeLimit;
    int framesLeft;
    int framesTail;
    int twoPlayers;
    unsigned char options[128 - 116];
    int demonstration;
    unsigned char queues[2216 - 132];
    DisplayEventMask events;

    const DisplayedRaceRecord *record() const {
        return static_cast<const DisplayedRaceRecord *>(database->race);
    }
    DynamicsConductor *conductor() const { return grid->entries[0]->car->conductor; }
    const char *name(RaceDatabaseView *view) const {
        return raceCategoryDescription(view, category);
    }
};

#endif
