#include "core/garage/time_attack_record.h"
#include "gt3/edition.h"
#include "core/garage/record_data.h"
#include "core/system/clock_words.h"
#include <string.h>

void TimeAttackRecordTable::clearEntry(int index) {
    times[index] = 0x157529ff;
    carCodes[index][0] = '\0';
    carIds[index] = 0;
    dates[index] = 0;
    __builtin_memcpy(driverNames[index].name, "------------------------------", 31);
}

void TimeAttackRecordTable::clearAll() {
    for (int i = 0; i < 12; i++) {
        clearEntry(i);
    }
}

int TimeAttackRecordTable::findTimeRank(unsigned int time) const {
    int rank = 0;
    for (; rank < 12; rank++) {
        if (times[rank] == 0x157529ff) {
            break;
        }
#if GT3_STRICT_GHOST_TIEBREAK
        if (time < times[rank]) {
            break;
        }
#else
        if (times[rank] >= time) {
            break;
        }
#endif
    }
    return (rank < 12) ? rank : -1;
}

int TimeAttackRecordTable::insertTime(unsigned int time) {
    int rank = findTimeRank(time);
    if (rank >= 0) {
        int i = 11;
        while (i > rank) {
            times[i] = times[i - 1];
            i--;
        }
        times[rank] = time;
        return rank;
    }
    return -1;
}

unsigned int TimeAttackRecordTable::getTime(int index) const {
    return times[index];
}

void TimeAttackRecordTable::insertCarCode(const char *code, int rank) {
    int i = 11;
    while (i > rank) {
        strcpy(carCodes[i], carCodes[i - 1]);
        i--;
    }
    int len = strlen(code);
    char *buf = (char *)__builtin_alloca(len);
    strcpy(buf, code);
    if (len >= 16) {
        buf[15] = '\0';
    }
    strcpy(carCodes[rank], buf);
    insertDate(rank);
}

const char *TimeAttackRecordTable::getCarCode(int index) const {
    return carCodes[index];
}

void TimeAttackRecordTable::insertCarId(unsigned long carId, int rank) {
    int i = 11;
    while (i > rank) {
        carIds[i] = carIds[i - 1];
        i--;
    }
    carIds[rank] = carId;
}

unsigned long TimeAttackRecordTable::getCarId(int index) const {
    return carIds[index];
}

void TimeAttackRecordTable::insertDriverName(const char *name, int rank) {
    int i = 11;
    while (i > rank) {
        driverNames[i] = driverNames[i - 1];
        i--;
    }
    driverNames[rank] = *(const RecordDriverName *)name;
}

const char *TimeAttackRecordTable::getDriverName(int index) const {
    return driverNames[index].name;
}

void TimeAttackRecordTable::insertDate(int rank) {
    int i = 11;
    while (i > rank) {
        dates[i] = dates[i - 1];
        i--;
    }
    dates[rank] = gameClock::lowWord();
}

unsigned int TimeAttackRecordTable::getDate(int index) const {
    return dates[index];
}

void TimeAttackRecordTable::eraseEntry(int rank) {
    for (int i = rank; i < 11; i++) {
        times[i] = times[i + 1];
        strcpy(carCodes[i], carCodes[i + 1]);
        carIds[i] = carIds[i + 1];
        dates[i] = dates[i + 1];
        driverNames[i] = driverNames[i + 1];
    }
    clearEntry(11);
}

int TimeAttackRecordTable::serializedSize() {
    return sizeof(TimeAttackRecordTable);
}

const void *TimeAttackRecordTable::load(const void *src, int) {
    memcpy(this, src, sizeof(*this));
    return (const char *)src + sizeof(*this);
}

void *TimeAttackRecordTable::save(void *dst) const {
    memcpy(dst, this, sizeof(*this));
    return (char *)dst + sizeof(*this);
}

TimeAttackRecordSet::TimeAttackRecordSet() {
    clearAll();
}

void TimeAttackRecordSet::clearAll() {
    for (int i = 0; i < 44; i++) {
        tables[i].clearAll();
    }
}

TimeAttackRecordTable *TimeAttackRecordSet::getTable(const char *courseName) {
    int idx = findCompactRecord((const GroupedRecords *)getCourseDatabase(), courseName, (int)"TIME_ATTACK");
    return &tables[idx];
}

int TimeAttackRecordSet::findTimeRank(const char *courseName, unsigned int time) {
    return getTable(courseName)->findTimeRank(time);
}

int TimeAttackRecordSet::insertTime(const char *courseName, unsigned int time) {
    return getTable(courseName)->insertTime(time);
}

unsigned int TimeAttackRecordSet::getTime(const char *courseName, int index) {
    return getTable(courseName)->getTime(index);
}

void TimeAttackRecordSet::insertCarCode(const char *courseName, const char *code, int rank) {
    getTable(courseName)->insertCarCode(code, rank);
}

const char *TimeAttackRecordSet::getCarCode(const char *courseName, int index) {
    return getTable(courseName)->getCarCode(index);
}

void TimeAttackRecordSet::insertCarId(const char *courseName, unsigned long carId, int rank) {
    getTable(courseName)->insertCarId(carId, rank);
}

unsigned long TimeAttackRecordSet::getCarId(const char *courseName, int index) {
    return getTable(courseName)->getCarId(index);
}

void TimeAttackRecordSet::insertDriverName(const char *courseName, const char *name, int rank) {
    getTable(courseName)->insertDriverName(name, rank);
}

const char *TimeAttackRecordSet::getDriverName(const char *courseName, int index) {
    return getTable(courseName)->getDriverName(index);
}

unsigned int TimeAttackRecordSet::getDate(const char *courseName, int index) {
    return getTable(courseName)->getDate(index);
}

void TimeAttackRecordSet::eraseEntry(const char *courseName, int rank) {
    getTable(courseName)->eraseEntry(rank);
}

int TimeAttackRecordSet::serializedSize() {
    return TimeAttackRecordTable::serializedSize() * 44;
}

const void *TimeAttackRecordSet::load(const void *src) {
    for (int i = 0; i < 44; i++) {
        src = tables[i].load(src);
    }
    return src;
}

void *TimeAttackRecordSet::save(void *dst) const {
    for (int i = 0; i < 44; i++) {
        dst = tables[i].save(dst);
    }
    return dst;
}
