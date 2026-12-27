#ifndef CORE_GARAGE_LICENSE_RECORDS_H
#define CORE_GARAGE_LICENSE_RECORDS_H

#include "core/garage/machine_test_record.h"

struct LicenseResults {
    int medal;
    char carCodes[6][16];
    unsigned times[6];
    unsigned dates[6];
    RecordDriverName driverNames[6];

    void clear();
    void improve(int);
    int insertTime(unsigned);
    void insertCarCode(const char *, int);
    const char *getCarCode(int) const;
    void insertDate(int);
    void insertDriverName(const char *, int);
    const char *getDriverName(int) const;
    void eraseEntry(int);
    const void *load(const void *, int);
    void *save(void *) const;
};

// Six groups of eight tests. clear() runs one group further, into the course ranks that follow in
// the game status and are cleared next.
struct LicenseRecords {
    LicenseResults tests[6][8];

    LicenseRecords();
    int complete(int group, int skipLast) const;
    bool allGold(int group) const;
    int highestComplete() const;
    unsigned testTime(int group, int test, unsigned rank) const;
    unsigned testDate(int group, int test, unsigned rank) const;
    void clear();
    void improve(int, int, int);
    void awardBronze(int);
    int insertTime(int, int, unsigned);
    void insertCarCode(int, int, const char *, int);
    const char *getCarCode(int, int, int);
    void insertDriverName(int, int, const char *, int);
    const char *getDriverName(int, int, int);
    void eraseEntry(int, int, int);
    const void *load(const void *, int);
    void *save(void *) const;
};

#endif
