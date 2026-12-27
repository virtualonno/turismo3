#ifndef CORE_RACE_RACE_DATABASE_H
#define CORE_RACE_RACE_DATABASE_H

#include "core/garage/car_information.h"
#include "core/race/race_target_time.h"

#ifdef __GNUG__
#pragma interface
#endif

struct RaceRecord {
    unsigned long id;
    unsigned long category;
    unsigned char settings[384];
    unsigned long flags;
    unsigned char conditions[44];
    RaceTargetTime targets[3];
};

struct RaceCategoryRecord {
    unsigned long id;
    unsigned char type;
    unsigned char reserved;
    unsigned short name;
    unsigned short description;
    unsigned short label;
};

struct RaceDatabaseView {
    void *tables;
    const char *names;
    const char *descriptions;
    void *ops;
    unsigned long raceId;
    const RaceRecord *race;
    unsigned long categoryId;
    unsigned char tail[0x30 - 0x20];
};

extern "C" unsigned long carDatabaseKey(const char *);
int selectRace(RaceDatabaseView *db, unsigned long key);

// The parameter database, open on one of its races.
class RaceDataBase : public CarDataBase {
    unsigned long m_raceId;
    const RaceRecord *m_race;
    unsigned long m_categoryId;

public:
    RaceDataBase();
    virtual ~RaceDataBase();
    RaceDatabaseView *view() { return reinterpret_cast<RaceDatabaseView *>(this); }
    int select(unsigned long key) { return selectRace(view(), key); }
    const RaceRecord *race() const { return m_race; }
    unsigned long categoryId() const { return m_categoryId; }
};

typedef RaceDataBase ScopedRaceDb;

#endif
