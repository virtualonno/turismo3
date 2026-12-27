#include "core/garage/machine_test_record.h"
#include "gt3/edition.h"
#include "core/garage/record_data.h"
#include "core/system/clock_words.h"
#include <string.h>

void CourseRecordTable::clearEntry(int index) {
    times[index] = 0x157529ff;
    carCodes[index][0] = '\0';
    carIds[index] = 0;
    dates[index] = 0;
    __builtin_memcpy(driverNames[index].name, "------------------------------", 31);
}

void CourseRecordTable::clearAll() {
    for (int i = 0; i < 12; i++) {
        clearEntry(i);
    }
}

void CourseRecordTable::clearSpeedEntry(int index) {
    times[index] = 0;
    carCodes[index][0] = '\0';
    carIds[index] = 0;
    dates[index] = 0;
}

void CourseRecordTable::clearSpeedAll() {
    for (int i = 0; i < 12; i++) {
        clearSpeedEntry(i);
    }
}

int CourseRecordTable::findTimeRank(unsigned int time) const {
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

int CourseRecordTable::insertTime(unsigned int time) {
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

unsigned int CourseRecordTable::getTime(int index) const {
    return times[index];
}

int CourseRecordTable::findMaxSpeedRank(float speed) const {
    int rank = 0;
    for (; rank < 12; rank++) {
#if GT3_STRICT_GHOST_TIEBREAK
        if (times[rank] < (unsigned int)(int)(speed * 100000.0f)) {
            break;
        }
#else
        if ((float)times[rank] * 1e-5f <= speed) {
            break;
        }
#endif
    }
    return (rank < 12) ? rank : -1;
}

int CourseRecordTable::insertMaxSpeed(float speed) {
    int rank = findMaxSpeedRank(speed);
    if (rank >= 0) {
        int i = 11;
        while (i > rank) {
            times[i] = times[i - 1];
            i--;
        }
        times[rank] = (int)(speed * 100000.0f);
        return rank;
    }
    return -1;
}

float CourseRecordTable::getMaxSpeed(int index) const {
    return (float)times[index] * 1e-5f;
}

void CourseRecordTable::insertCarCode(const char *code, int rank) {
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

const char *CourseRecordTable::getCarCode(int index) const {
    return carCodes[index];
}

void CourseRecordTable::insertCarId(unsigned long carId, int rank) {
    int i = 11;
    while (i > rank) {
        carIds[i] = carIds[i - 1];
        i--;
    }
    carIds[rank] = carId;
}

unsigned long CourseRecordTable::getCarId(int index) const {
    return carIds[index];
}

void CourseRecordTable::insertDriverName(const char *name, int rank) {
    int i = 11;
    while (i > rank) {
        driverNames[i] = driverNames[i - 1];
        i--;
    }
    driverNames[rank] = *(const RecordDriverName *)name;
}

const char *CourseRecordTable::getDriverName(int index) const {
    return driverNames[index].name;
}

void CourseRecordTable::insertDate(int rank) {
    int i = 11;
    while (i > rank) {
        dates[i] = dates[i - 1];
        i--;
    }
    dates[rank] = gameClock::lowWord();
}

unsigned int CourseRecordTable::getDate(int index) const {
    return dates[index];
}

void CourseRecordTable::eraseEntry(int rank, int isMaxSpeed) {
    for (int i = rank; i < 11; i++) {
        times[i] = times[i + 1];
        strcpy(carCodes[i], carCodes[i + 1]);
        carIds[i] = carIds[i + 1];
        dates[i] = dates[i + 1];
        driverNames[i] = driverNames[i + 1];
    }
    if (isMaxSpeed != 0) {
        clearSpeedEntry(11);
    } else {
        clearEntry(11);
    }
}

int CourseRecordTable::serializedSize() {
    return sizeof(CourseRecordTable);
}

const void *CourseRecordTable::load(const void *src, int) {
    memcpy(this, src, sizeof(*this));
    return (const char *)src + sizeof(*this);
}

void *CourseRecordTable::save(void *dst) const {
    memcpy(dst, this, sizeof(*this));
    return (char *)dst + sizeof(*this);
}

MachineTestRecordSet::MachineTestRecordSet() {
    clearAll();
}

void MachineTestRecordSet::clearAll() {
    tables[0].clearAll();
    tables[1].clearAll();
    tables[2].clearSpeedAll();
}

CourseRecordTable *MachineTestRecordSet::getTable(int mode) {
    return &tables[mode];
}

int MachineTestRecordSet::findTimeRank(int mode, unsigned int time) {
    return getTable(mode)->findTimeRank(time);
}

int MachineTestRecordSet::insertTime(int mode, unsigned int time) {
    return getTable(mode)->insertTime(time);
}

unsigned int MachineTestRecordSet::getTime(int mode, int index) {
    return getTable(mode)->getTime(index);
}

int MachineTestRecordSet::findMaxSpeedRank(int mode, float speed) {
    return getTable(mode)->findMaxSpeedRank(speed);
}

int MachineTestRecordSet::insertMaxSpeed(int mode, float speed) {
    return getTable(mode)->insertMaxSpeed(speed);
}

float MachineTestRecordSet::getMaxSpeed(int mode, int index) {
    return getTable(mode)->getMaxSpeed(index);
}

void MachineTestRecordSet::insertCarCode(int mode, const char *code, int rank) {
    getTable(mode)->insertCarCode(code, rank);
}

const char *MachineTestRecordSet::getCarCode(int mode, int index) {
    return getTable(mode)->getCarCode(index);
}

void MachineTestRecordSet::insertCarId(int mode, unsigned long carId, int rank) {
    getTable(mode)->insertCarId(carId, rank);
}

unsigned long MachineTestRecordSet::getCarId(int mode, int index) {
    return getTable(mode)->getCarId(index);
}

void MachineTestRecordSet::insertDriverName(int mode, const char *name, int rank) {
    tables[mode].insertDriverName(name, rank);
}

const char *MachineTestRecordSet::getDriverName(int mode, int index) {
    return tables[mode].getDriverName(index);
}

unsigned int MachineTestRecordSet::getDate(int mode, int index) {
    return getTable(mode)->getDate(index);
}

void MachineTestRecordSet::eraseEntry(int mode, int rank) {
    getTable(mode)->eraseEntry(rank, mode == 2);
}

int MachineTestRecordSet::serializedSize() {
    return CourseRecordTable::serializedSize() * 3;
}

const void *MachineTestRecordSet::load(const void *src) {
    for (int i = 0; i < 3; i++) {
        src = tables[i].load(src);
    }
    return src;
}

void *MachineTestRecordSet::save(void *dst) const {
    for (int i = 0; i < 3; i++) {
        dst = tables[i].save(dst);
    }
    return dst;
}
