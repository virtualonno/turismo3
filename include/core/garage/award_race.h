#ifndef CORE_GARAGE_AWARD_RACE_H
#define CORE_GARAGE_AWARD_RACE_H

#include "core/race/race_database.h"

struct RankedRace : RaceRecord {
    unsigned char reserved[485 - sizeof(RaceRecord)];
    unsigned char rank;
};

// The selected record is read through the real race database view until the
// query finishes.  The old local wrapper forged RaceDataBase's ABI with
// constructor and destructor aliases while retaining the same object layout.
typedef RaceDataBase AwardRace;

static inline const RankedRace *awardRaceRecord(const AwardRace &race) {
    return reinterpret_cast<const RankedRace *>(race.race());
}

#endif
