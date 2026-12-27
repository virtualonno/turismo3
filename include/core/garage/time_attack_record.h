#ifndef CORE_GARAGE_TIME_ATTACK_RECORD_H
#define CORE_GARAGE_TIME_ATTACK_RECORD_H

#include "core/garage/machine_test_record.h"

class TimeAttackRecordTable {
public:
    unsigned int times[12];
    char carCodes[12][16];
    unsigned long carIds[12];
    unsigned int dates[12];
    RecordDriverName driverNames[12];

    void clearEntry(int index);
    void clearAll();
    int findTimeRank(unsigned int time) const;
    int insertTime(unsigned int time);
    unsigned int getTime(int index) const;
    void insertCarCode(const char *code, int rank);
    const char *getCarCode(int index) const;
    void insertCarId(unsigned long carId, int rank);
    unsigned long getCarId(int index) const;
    void insertDriverName(const char *name, int rank);
    const char *getDriverName(int index) const;
    void insertDate(int rank);
    unsigned int getDate(int index) const;
    void eraseEntry(int rank);
    static int serializedSize();
    const void *load(const void *src, int = 0);
    void *save(void *dst) const;
};

class TimeAttackRecordSet {
public:
    TimeAttackRecordTable tables[44];

    TimeAttackRecordSet();
    void clearAll();
    TimeAttackRecordTable *getTable(const char *courseName);
    int findTimeRank(const char *courseName, unsigned int time);
    int insertTime(const char *courseName, unsigned int time);
    unsigned int getTime(const char *courseName, int index);
    void insertCarCode(const char *courseName, const char *code, int rank);
    const char *getCarCode(const char *courseName, int index);
    void insertCarId(const char *courseName, unsigned long carId, int rank);
    unsigned long getCarId(const char *courseName, int index);
    void insertDriverName(const char *courseName, const char *name, int rank);
    const char *getDriverName(const char *courseName, int index);
    unsigned int getDate(const char *courseName, int index);
    void eraseEntry(const char *courseName, int rank);
    static int serializedSize();
    const void *load(const void *src);
    void *save(void *dst) const;
};

#endif
