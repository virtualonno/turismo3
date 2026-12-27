#ifdef __GNUG__
#pragma implementation "race_mode_database_deferred.h"
#endif
#include "core/garage/race_mode_database.h"
#include "core/garage/parameter_database.h"
#include "race_mode_database_deferred.h"

#include "core/system/database_io.h"
#include "core/system/pdistd_heap.h"

#include "core/garage/setting_archive.h"

#include "gt3/compiler.h"

#include "gt3/edition.h"

RaceModeDatabase::RaceModeDatabase() : modes(0), details(0), mode(0), detail(0) {}

RaceModeDatabase::~RaceModeDatabase() {}

ModeTable *RaceModeDatabase::readTable(const char *path, void *memory, int size) {
    if (!readDatabaseFile(path, memory, size, 1, &databaseIoContext))
        return 0;
    return static_cast<ModeTable *>(memory);
}

int RaceModeDatabase::load() {
    if (modes)
        pdistd::free(modes);
    void *buf = pdistd::memalign(64, 0x2000);
    modes = readTable("database/racemode.db", buf, 0x2000);
    if (!modes)
        return 0;
    if (details)
        pdistd::free(details);
    buf = pdistd::memalign(64, 0x3000);
    details = readTable("database/racedetail.db", buf, 0x3000);
    return details != 0;
}

void RaceModeDatabase::release() {
    if (modes)
        pdistd::free(modes);
    if (details)
        pdistd::free(details);
}

int RaceModeDatabase::selectName(const char *name) {
    return selectKey(carDatabaseKey(name));
}

int RaceModeDatabase::selectKey(unsigned long key) {
    int index = findDatabaseKeyIndex(modes, key);
    if (index == -1)
        return 0;
    mode = reinterpret_cast<ModeRecord *>(modes->row(index));
    return 1;
}

int RaceModeDatabase::selectId(int id) {
    int count = modes->count;
    for (int i = 0; i < count; ++i) {
        ModeRecord *record = reinterpret_cast<ModeRecord *>(modes->row(i));
        if (record->id == id) {
            mode = record;
            return 1;
        }
    }
    return 0;
}

int findRaceLayout(void *database, const char *name) {
    ModeTable *&modes = static_cast<RaceModeDatabase *>(database)->modes;
    int index = findDatabaseKeyIndex(modes, carDatabaseKey(name));
    return index == -1 ? -1 : reinterpret_cast<ModeRecord *>(modes->row(index))->id;
}

int RaceModeDatabase::detailCount() {
    unsigned long *keys = mode->details;
    unsigned long empty = carDatabaseKey("(Null)");
    int i;
    for (i = 0; i < 32; ++i)
        if (keys[i] == empty)
            break;
    return i;
}

int RaceModeDatabase::selectDetail(int i) {
    if (i >= detailCount())
        return 0;
    unsigned long *key = mode->details;
    key += i;
    int index = findDatabaseKeyIndex(details, *key);
    if (index == -1)
        return 0;
    detail = details->row(index);
    return 1;
}

RaceModeDatabase raceModeDatabase;
