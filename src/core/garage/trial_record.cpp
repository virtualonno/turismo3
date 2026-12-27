#include "core/garage/trial_record.h"
#include "core/garage/award_race.h"
#include "core/system/clock_words.h"
#include "gt3/edition.h"
#include <string.h>

static void *(*const copyRecord)(void *, const void *, unsigned int) = memcpy;

// The holders of the default times.
const char *trialCarCodes[30] = {
    "T.Izumi", "N.Ishibashi", "S.Ebihara", "J.Kobayashi", "Y.Matsumoto", "T.Yokouchi",
    "M.Hasegawa", "K.Miyata", "S.Sawamura", "T.Murase", "T.Ikegami", "M.Suzaki", "M.Goto",
    "S.Ikiuo", "T.Tejima", "Y.Yasuhara", "M.Kitagawa", "Y.Aoki", "Y.Kurata", "M.Fujita",
    "S.Takano", "K.Takayama", "D.Takeuchi", "M.Sakakibara", "T.Kagaya", "N.Takama",
    "Y.Takahashi", "K.Yamauchi", "S.Takasugi", "K.Minemura",
};

const char *defaultTrialCar(int index) {
    return trialCarCodes[index];
}

void TrialRecordTable::clearEntry(int index) {
    times[index] = 0x157529ff;
    carCodes[index][0] = '\0';
    dates[index] = 0;
    __builtin_memcpy(driverNames[index].name, "------------------------------", 31);
}

void TrialRecordTable::clearAll() {
    for (int i = 0; i < 12; i++) {
        clearEntry(i);
    }
}

int TrialRecordTable::findTimeRank(unsigned int time) const {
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

int TrialRecordTable::insertTime(unsigned int time) {
    int rank = findTimeRank(time);
    if (rank >= 0) {
        int i = 11;
        while (i > rank) {
            times[i] = times[i - 1];
            i--;
        }
        times[rank] = time;
        best.improve(rank);
        return rank;
    }
    return -1;
}

unsigned int TrialRecordTable::getTime(int index) const {
    return times[index];
}

int TrialRecordTable::insertRankedTime(unsigned time) {
    int i = 0;
    while (i < 12 && times[i] != 0x157529ff && GT3_RECORD_TIME_PRECEDES(times[i], time))
        ++i;
    if (i < 12) {
        for (int j = 11; j > i; --j)
            times[j] = times[j - 1];
        times[i] = time;
        return i;
    }
    return -1;
}

void TrialRecordTable::insertCarCode(const char *code, int rank) {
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

const char *TrialRecordTable::getCarCode(int index) const {
    const char *code = carCodes[index];
    if (*code < 0) return defaultTrialCar(~*code);
    return code;
}

void TrialRecordTable::insertDriverName(const char *name, int rank) {
    int i = 11;
    while (i > rank) {
        driverNames[i] = driverNames[i - 1];
        i--;
    }
    driverNames[rank] = *(const RecordDriverName *)name;
}

const char *TrialRecordTable::getDriverName(int index) const {
    return driverNames[index].name;
}

void TrialRecordTable::insertDate(int rank) {
    int i = 11;
    while (i > rank) {
        dates[i] = dates[i - 1];
        i--;
    }
    dates[rank] = gameClock::lowWord();
}

unsigned int TrialRecordTable::getDate(int index) const {
    if (carCodes[index][0] < 0) return 0x027cc4bc;
    return dates[index];
}

void TrialRecordTable::eraseEntry(int rank) {
    for (int i = rank; i < 11; i++) {
        times[i] = times[i + 1];
        strcpy(carCodes[i], carCodes[i + 1]);
        dates[i] = dates[i + 1];
        driverNames[i] = driverNames[i + 1];
    }
    clearEntry(11);
}

int TrialRecordTable::isPlayer(int index) const {
    if (carCodes[index][0] < 0) return 0;
    return 1;
}

struct TrialRecordBlock {
    char data[672];
    int rank;
    static int packedSize();
    unsigned write(unsigned dest) const;
};

int TrialRecordBlock::packedSize() {
    return bestRankPackedSize() + 672;
}

unsigned readCourseTimes(char *record, const char *src, int mode) {
    copyRecord(record, src, 672);
    return reinterpret_cast<unsigned (*)(unsigned, unsigned, int)>(loadBestRank)((unsigned)(record + 672), (unsigned)(src + 672), mode);
}

unsigned TrialRecordBlock::write(unsigned dest) const {
    memcpy((void *)dest, this, sizeof(data));
    return saveBestRank((unsigned)&rank, dest + sizeof(data));
}

const char *trialRaceCodes[10] = {
    "AT010001", "AT020001", "AT030001", "AT040001", "AT050001", "AT060001", "AT070001", "AT080001", "AT090001", "AT100001",
};

TrialRecordSet::TrialRecordSet() {
    reset();
}

void TrialRecordSet::reset() {
    for (int i = 0; i < 10; ++i) tables[i].clearAll();
    // Negative first bytes index the default cars, continuing across courses.
    char code[2];
    code[0] = -1;
    code[1] = 0;
    for (int i = 0; i < 10; ++i) {
        AwardRace db;
        db.select(carDatabaseKey(trialRaceCodes[i]));
        TrialRecordTable &table = tables[i];
        table.insertCarCode(code, table.insertRankedTime(
            db.race()->targets[0].minutes * 60000 + db.race()->targets[0].seconds * 1000
            + db.race()->targets[0].milliseconds));
        --code[0];
        table.insertCarCode(code, table.insertRankedTime(
            db.race()->targets[1].minutes * 60000 + db.race()->targets[1].seconds * 1000
            + db.race()->targets[1].milliseconds));
        --code[0];
        table.insertCarCode(code, table.insertRankedTime(
            db.race()->targets[2].minutes * 60000 + db.race()->targets[2].seconds * 1000
            + db.race()->targets[2].milliseconds));
        --code[0];
    }
}

int TrialRecordSet::findTimeRank(int course, unsigned int time) {
    return tables[course].findTimeRank(time);
}

int TrialRecordSet::insertTime(int course, unsigned int time) {
    return tables[course].insertTime(time);
}

unsigned int TrialRecordSet::getTime(int course, int index) {
    return tables[course].getTime(index);
}

void TrialRecordSet::insertCarCode(int course, const char *code, int rank) {
    tables[course].insertCarCode(code, rank);
}

const char *TrialRecordSet::getCarCode(int course, int index) {
    return tables[course].getCarCode(index);
}

void TrialRecordSet::insertDriverName(int course, const char *name, int rank) {
    tables[course].insertDriverName(name, rank);
}

const char *TrialRecordSet::getDriverName(int course, int index) {
    return tables[course].getDriverName(index);
}

unsigned int TrialRecordSet::getDate(int course, int index) {
    return tables[course].getDate(index);
}

void TrialRecordSet::eraseEntry(int course, int rank) {
    tables[course].eraseEntry(rank);
}

int TrialRecordSet::isPlayer(int course, int index) {
    return tables[course].isPlayer(index);
}

static inline int bestRank(TrialRecordTable *table) { return table->best.rank; }

int countTrialWins(TrialRecordSet *set) {
    int wins = 0;
    for (int i = 0; i < 10; ++i)
        if (!bestRank(&set->tables[i])) ++wins;
    return wins;
}

int trialRecordCount(void) {
    return 10;
}

bool allTrialsCleared(const TrialRecordBlock *records) {
    int i;
    for (i = 0; i < 10; ++i) {
        if (records->rank != 0)
            break;
        ++records;
    }
    if (i < 10) return false;
    return true;
}

int trialRecordBytes() {
    return TrialRecordBlock::packedSize() * 10;
}

unsigned readCourseTimeSet(char *record, unsigned source, int mode) {
    char *end = record + 6760;
    do {
        source = readCourseTimes(record, (const char *)source, mode);
        record += 676;
    } while ((int)record < (int)end);
    return source;
}

unsigned writeTrialRecords(const TrialRecordBlock *records, unsigned dest) {
    const TrialRecordBlock *end = records + 10;
    do {
        dest = records->write(dest);
        ++records;
    } while ((int)records < (int)end);
    return dest;
}
