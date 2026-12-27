#include <string.h>
#include "gt3/edition.h"
#include "core/garage/license_records.h"
#include "core/system/clock_words.h"
#include "core/garage/garage_car_list.h"

void LicenseResults::clear() {
    medal = -1;
    for (int i = 0; i < 6; ++i) {
        carCodes[i][0] = 0;
        times[i] = 0x157529ff;
        dates[i] = 0;
        __builtin_memcpy(driverNames[i].name, "------------------------------", 31);
    }
}

int licenseResultMedal(unsigned int results) {
    return ((LicenseResults *)results)->medal;
}

void LicenseResults::improve(int candidate) {
    if (medal == -1 || candidate < medal) medal = candidate;
}

int LicenseResults::insertTime(unsigned time) {
    int rank = 0;
    for (; rank < 6; ++rank) {
        if (times[rank] == 0x157529ff) break;
#if GT3_STRICT_GHOST_TIEBREAK
        if (time < times[rank]) break;
#else
        if (times[rank] >= time) break;
#endif
    }
    if (rank < 6) {
        for (int i = 5; i > rank; --i) times[i] = times[i - 1];
        times[rank] = time;
        return rank;
    }
    return -1;
}

unsigned int licenseResultTime(unsigned int results, unsigned int rank) {
    return ((LicenseResults *)results)->times[rank];
}

void LicenseResults::insertCarCode(const char *code, int rank) {
    int i = 5;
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

const char *LicenseResults::getCarCode(int index) const {
    const char *code = carCodes[index];
    return code;
}

void LicenseResults::insertDate(int rank) {
    int i = 5;
    while (i > rank) {
        dates[i] = dates[i - 1];
        i--;
    }
    dates[rank] = gameClock::lowWord();
}

void LicenseResults::insertDriverName(const char *name, int rank) {
    int i = 5;
    while (i > rank) {
        driverNames[i] = driverNames[i - 1];
        i--;
    }
    driverNames[rank] = *(const RecordDriverName *)name;
}

const char *LicenseResults::getDriverName(int index) const {
    return driverNames[index].name;
}

unsigned int licenseResultDate(unsigned int results, unsigned int rank) {
    return ((LicenseResults *)results)->dates[rank];
}

void LicenseResults::eraseEntry(int rank) {
    for (int i = rank; i < 5; ++i) {
        times[i] = times[i + 1];
        strcpy(carCodes[i], carCodes[i + 1]);
        dates[i] = dates[i + 1];
        driverNames[i] = driverNames[i + 1];
    }
    times[5] = 0x157529ff;
    carCodes[5][0] = 0;
    dates[5] = 0;
}

int licenseResultsPackedSize(void) {
    return sizeof(LicenseResults);
}

const void *LicenseResults::load(const void *src, int) {
    memcpy(this, src, sizeof(*this));
    return (const char *)src + sizeof(*this);
}

void *LicenseResults::save(void *dst) const {
    memcpy(dst, this, sizeof(*this));
    return (char *)dst + sizeof(*this);
}

LicenseRecords::LicenseRecords() {
    clear();
}

void LicenseRecords::clear() {
    for (int i = 0; i < 7; ++i) {
        for (int j = 0; j < 8; ++j) tests[i][j].clear();
    }
}

int licenseRecordMedal(unsigned int records, unsigned int group, unsigned int test) {
    return licenseResultMedal((unsigned int)&((LicenseRecords *)records)->tests[group][test]);
}

void LicenseRecords::improve(int group, int test, int medal) {
    tests[group][test].improve(medal);
}

int LicenseRecords::complete(int group, int skipLast) const {
    for (int i = 0; i < (skipLast ? 7 : 8); ++i)
        if (licenseResultMedal((unsigned)&tests[group][i]) == -1)
            return 0;
    return 1;
}

bool LicenseRecords::allGold(int group) const {
    for (int i = 0; i < 8; ++i)
        if (licenseResultMedal((unsigned)&tests[group][i]) != 0)
            return 0;
    return 1;
}

int LicenseRecords::highestComplete() const {
    for (int group = 4; group >= 0; --group)
        if (complete(group, 0))
            return group;
    return -1;
}

void LicenseRecords::awardBronze(int group) {
    for (int i = 0; i < 8; ++i) tests[group][i].improve(2);
}

struct LicenseGroup { LicenseResults tests[8]; };

int countLicenseMedals(void *records, int medal) {
    int count = 0;
    LicenseGroup *groups = (LicenseGroup *)records;
    for (int group = 0; group < 6; ++group)
        for (int i = 0; i < 8; ++i)
            if (licenseResultMedal((unsigned)&groups[group].tests[i]) == medal) ++count;
    return count;
}

int LicenseRecords::insertTime(int group, int test, unsigned int time) {
    return tests[group][test].insertTime(time);
}

unsigned LicenseRecords::testTime(int group, int test, unsigned rank) const {
    return licenseResultTime((unsigned)&tests[group][test], rank);
}

void LicenseRecords::insertCarCode(int group, int test, const char *code, int rank) {
    tests[group][test].insertCarCode(code, rank);
}

const char *LicenseRecords::getCarCode(int group, int test, int index) {
    return tests[group][test].getCarCode(index);
}

void LicenseRecords::insertDriverName(int group, int test, const char *name, int rank) {
    tests[group][test].insertDriverName(name, rank);
}

const char *LicenseRecords::getDriverName(int group, int test, int index) {
    return tests[group][test].getDriverName(index);
}

unsigned LicenseRecords::testDate(int group, int test, unsigned rank) const {
    return licenseResultDate((unsigned)&tests[group][test], rank);
}

void LicenseRecords::eraseEntry(int group, int test, int rank) {
    tests[group][test].eraseEntry(rank);
}

int countLicensePasses(LicenseGroup *groups) {
    int count = 0;
    for (int group = 0; group < 6; ++group)
        for (int i = 0; i < 8; ++i)
            if (licenseResultMedal((unsigned)&groups[group].tests[i]) != -1) ++count;
    return count;
}

int licenseTotalTestCount(void) {
    return 48;
}

int licenseRecordBytes() {
    return licenseResultsPackedSize() * 48;
}

// Only the six standard license groups are serialized.
const void *LicenseRecords::load(const void *src, int version) {
    for (int i = 0; i < 6; ++i) {
        for (int j = 0; j < 8; ++j) src = tests[i][j].load(src, version);
    }
    return src;
}

void *LicenseRecords::save(void *dst) const {
    for (int i = 0; i < 6; ++i) {
        for (int j = 0; j < 8; ++j) dst = tests[i][j].save(dst);
    }
    return dst;
}
