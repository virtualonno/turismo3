#ifndef CORE_RACE_SAVED_GARAGE_H
#define CORE_RACE_SAVED_GARAGE_H

#include "core/garage/course_best.h"
#include "core/garage/course_flags.h"
#include "core/garage/course_ranks.h"
#include "core/garage/entry_list.h"
#include "core/garage/event_times.h"
#include "core/garage/garage_entries.h"
#include "core/garage/garage_records.h"
#include "core/garage/license_records.h"
#include "core/garage/time_attack_record.h"
#include "core/garage/trial_record.h"
#include "gt3/edition.h"

/* How the career is going. The save keeps this block as it lies in memory. */
struct CareerStatus {
    int days;                           // counted from 1
    int starts, finishes, wins;
    long long money;
    long long prizeMoney;
    unsigned mileage;
    int nextCarIndex;                   // given to the next car added
    int selectedCar, riddenCar;         // positions on the car list, -1 for none
    int carCount, wheelCount;
    int inventoryReserved;
    int arcadeCourseLevel;              // how far the arcade courses are open
    int arcadeGroupsWon[12];            // the course groups won, on normal and then on hard
    char playerName[64];
    int trophies;
    int playedShortEnding, playedLongEnding;
    int prizeCars;
    unsigned firstFlags, secondFlags;
#if GT3_SAVED_GAME_RESUME
    int language;
    unsigned randomSeed;
    int reservedFlags[24];
#else
    int reservedFlags[26];
#endif
};

/* What a save holds, in the order it is written. */
struct SavedGarage {
    const int *dispatch;
    int header;
    CareerStatus status;
    GarageCarEntry carPool[200];
    InventoryList<GarageCarEntry> cars;
    WheelEntry wheelPool[200];
    InventoryList<WheelEntry> wheels;
    LicenseRecords licenses;
    CourseRanks courseRanks;
    CourseBests courseBests;
    EventTimeSet events;
    TrialRecordSet trials;
    TimeAttackRecordSet timeAttack;
    MachineTestRecordSet machineTest;
    CourseFlags courseFlags;
    EntryList championship;
    GarageRecordBlock records;

    unsigned char *sessionStorage() {
        return reinterpret_cast<unsigned char *>(this) + sizeof(SavedGarage) + 8;
    }

    void stampSession();
    void *save(void *buffer);
};

extern int languageInfo;
extern "C" void saveGarageSeed(SavedGarage *garage) __asm__("saveGarageRandom__FP18GarageRandomRecord");

// The Japanese release has one language and saves neither it nor the random seed.
inline void SavedGarage::stampSession() {
#if GT3_SAVED_GAME_RESUME
    status.language = languageInfo;
    saveGarageSeed(this);
#endif
}

#endif
