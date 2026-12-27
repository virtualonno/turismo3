#ifndef CORE_GARAGE_TRIAL_RECORD_H
#define CORE_GARAGE_TRIAL_RECORD_H

#include "core/garage/best_rank.h"
#include "core/garage/machine_test_record.h"
#include "gt3/edition.h"

#if GT3_STRICT_GHOST_TIEBREAK
#define GT3_RECORD_TIME_PRECEDES(existing, candidate) ((existing) <= (candidate))
#else
#define GT3_RECORD_TIME_PRECEDES(existing, candidate) ((existing) < (candidate))
#endif

class TrialRecordTable {
public:
    unsigned int times[12];
    char carCodes[12][16];
    unsigned int dates[12];
    RecordDriverName driverNames[12];
    BestRank best;

    TrialRecordTable() { best.rank = 8; }
    void clearEntry(int index);
    void clearAll();
    int findTimeRank(unsigned int time) const;
    int insertTime(unsigned int time);
    int insertRankedTime(unsigned int time);
    unsigned int getTime(int index) const;
    void insertCarCode(const char *code, int rank);
    const char *getCarCode(int index) const;
    void insertDriverName(const char *name, int rank);
    const char *getDriverName(int index) const;
    void insertDate(int rank);
    unsigned int getDate(int index) const;
    void eraseEntry(int rank);
    int isPlayer(int index) const;
};

class TrialRecordSet {
public:
    TrialRecordTable tables[10];

    TrialRecordSet();
    void reset();
    int findTimeRank(int course, unsigned int time);
    int insertTime(int course, unsigned int time);
    unsigned int getTime(int course, int index);
    void insertCarCode(int course, const char *code, int rank);
    const char *getCarCode(int course, int index);
    void insertDriverName(int course, const char *name, int rank);
    const char *getDriverName(int course, int index);
    unsigned int getDate(int course, int index);
    void eraseEntry(int course, int rank);
    int isPlayer(int course, int index);
};

#endif
