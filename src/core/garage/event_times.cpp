#include "core/garage/event_times.h"
#include "core/garage/tuning_garage.h"
#include "gt3/edition.h"
#include "core/garage/grouped_records.h"
#include "core/race/race_database.h"
#include <string.h>
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"

extern "C" GroupedRecords *getCourseDatabase();

static void *(*const copyRecord)(void *, const void *, unsigned int) = memcpy;

EventTimes::EventTimes() {
    best.rank = 8;
    reset();
}

void EventTimes::reset() {
    for (int i = 3; i >= 0; --i)
        times[i] = 0x157529ff;
    best.rank = 8;
}

int EventTimes::improve(int rank) {
    return best.improve(rank);
}

int eventTimesBestRank(unsigned int event) {
    return ((EventTimes *)event)->best.rank;
}

int EventTimes::insert(unsigned time) {
    int i = 0;
#if GT3_STRICT_GHOST_TIEBREAK
    while (i < 4 && times[i] != 0x157529ff && times[i] <= time)
        ++i;
#else
    while (i < 4 && times[i] != 0x157529ff && times[i] < time)
        ++i;
#endif
    if (i < 4) {
        for (int j = 3; j > i; --j)
            times[j] = times[j - 1];
        times[i] = time;
        return i;
    }
    return -1;
}

unsigned int eventTimesAt(unsigned int event, unsigned int rank) {
    return ((EventTimes *)event)->times[rank];
}

struct EventRecordBlock {
    char data[16];
    int rank;
    static int packedSize();
    unsigned write(unsigned dest) const;
};

int EventRecordBlock::packedSize() {
    return bestRankPackedSize() + 16;
}

unsigned readEventTimes(char *record, const char *src, int mode) {
    copyRecord(record, src, 16);
    return reinterpret_cast<unsigned (*)(unsigned, unsigned, int)>(loadBestRank)((unsigned)(record + 16), (unsigned)(src + 16), mode);
}

unsigned EventRecordBlock::write(unsigned dest) const {
    memcpy((void *)dest, this, sizeof(data));
    return saveBestRank((unsigned)&rank, dest + sizeof(data));
}

EventTimeSet::EventTimeSet() {
    reset();
}

void EventTimeSet::reset() {
    EventTimes *entry = records;
    EventTimes *end = records + 144;
    do {
        entry->reset();
        ++entry;
    } while ((int)entry < (int)end);
}

int EventTimeSet::difficulty(const char *mode) const {
    switch (mode[1]) {
    case 'E': return 0;
    case 'N': return 1;
    case 'H': return 2;
    case 'P': return 3;
    default: return 4;
    }
}

EventTimes *EventTimeSet::lookup(const char *mode, unsigned long course) {
    int diff = difficulty(mode);
    int index = -1;
    if (diff >= 0 && diff < 4) {
        int found = -1;
        int i = 0;
        const char *group = "SINGLE_RACE";
        int count = getCourseDatabase()->compactCount((int)group);
        for (; i < count; ++i) {
            if (carDatabaseKey(reinterpret_cast<const char *>(getCourseDatabase()->compactKey(i, (int)group))) == course) {
                found = i;
                break;
            }
        }
        index = diff * count + found;
    }
    return &records[index];
}

void updateSingleRaceAwards(TuningGarage *garage);

EventTimes *EventTimeSet::singleRace(int difficulty, int course) {
    int count = getCourseDatabase()->compactCount((int)"SINGLE_RACE");
    return records + (difficulty * count + course);
}

void EventTimeSet::improve(const char *mode, unsigned long course, int rank) {
    if (lookup(mode, course)->improve(rank))
        updateSingleRaceAwards(getGarage());
}

int EventTimeSet::bestRank(const char *mode, unsigned long course) {
    return eventTimesBestRank((unsigned)lookup(mode, course));
}

int EventTimeSet::insert(const char *mode, int course, unsigned time) {
    return lookup(mode, (unsigned long)course)->insert(time);
}

unsigned EventTimeSet::timeAt(const char *mode, int course, unsigned index) {
    return eventTimesAt((unsigned)lookup(mode, (unsigned long)course), index);
}

int EventTimeSet::allCompleted(int difficulty, int count) {
    int ok = 1;
    int total = getCourseDatabase()->compactCount((int)"SINGLE_RACE");
    if (count < 0)
        count = total;
    for (int i = 0; i < count; ++i) {
        if (eventTimesBestRank((unsigned)&records[total * difficulty + i]) != 0) {
            ok = 0;
            break;
        }
    }
    return ok;
}

int allArcadeEasyCompleted(unsigned int events) {
    return reinterpret_cast<EventTimeSet *>(events)->allCompleted(0, -1);
}

int allArcadeNormalCompleted(unsigned int events) {
    return reinterpret_cast<EventTimeSet *>(events)->allCompleted(1, -1);
}

int allArcadeHardCompleted(unsigned int events) {
    return reinterpret_cast<EventTimeSet *>(events)->allCompleted(2, -1);
}

int allArcadeProCompleted(unsigned int events) {
    return reinterpret_cast<EventTimeSet *>(events)->allCompleted(3, -1);
}

int EventTimeSet::countTierCompletions() {
    int total = 0;
    int n = getCourseDatabase()->compactCount((int)"SINGLE_RACE");
    for (int i = 0; i < n; ++i) {
        if (eventTimesBestRank((unsigned)&records[i]) == 0 ||
            eventTimesBestRank((unsigned)&records[i + n]) == 0 ||
            eventTimesBestRank((unsigned)&records[i + n * 2]) == 0)
            ++total;
    }
    for (int i = 0; i < n; ++i) {
        if (eventTimesBestRank((unsigned)&records[i + n]) == 0 ||
            eventTimesBestRank((unsigned)&records[i + n * 2]) == 0)
            ++total;
    }
    for (int i = 0; i < n; ++i) {
        if (eventTimesBestRank((unsigned)&records[i + n * 2]) == 0)
            ++total;
    }
    return total;
}

int eventTimeSetTotalCount(void) {
    return 102;
}

int eventRecordBytes() {
    return EventRecordBlock::packedSize() * 144;
}

unsigned readEventTimeSet(char *record, unsigned source) {
    char *end = record + 2880;
    do {
        source = readEventTimes(record, (const char *)source, 0);
        record += 20;
    } while ((int)record < (int)end);
    return source;
}

unsigned writeEventRecords(const EventRecordBlock *records, unsigned dest) {
    const EventRecordBlock *end = records + 144;
    do {
        dest = records->write(dest);
        ++records;
    } while ((int)records < (int)end);
    return dest;
}
