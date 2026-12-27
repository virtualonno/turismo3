#include "core/garage/car_color_database.h"
#include "core/system/database_io.h"
#include "core/system/pdistd_heap.h"

extern "C" const char *stringsTableEntryAt(const char *strTable, int index);
extern int languageInfo;

CarColorDatabase::CarColorDatabase() : db(0), sdb(0) {
}

CarColorDatabase::~CarColorDatabase() {
}

void CarColorDatabase::load() {
    if (db != 0) {
        pdistd::free(db);
    }
    void *buf = pdistd::memalign(64, 0x32000);
    loadFromBuffer(buf, 0x32000);
}

int CarColorDatabase::loadFromBuffer(void *buf, int size) {
    if (readDatabaseFile("database/carcolor.db", buf, size, 1, &databaseIoContext) == 0) {
        return 0;
    }
    db = (CarColorDbHeader *)buf;
    int aligned = (db->dbSize + 63) & ~63;
    char *sdbBuf = (char *)buf + aligned;
    if (readDatabaseFile("database/carcolor.sdb", sdbBuf, size - aligned, 1, &databaseIoContext) == 0) {
        return 0;
    }
    sdb = sdbBuf;
    return 1;
}

const CarColorEntry *CarColorDatabase::findCarEntry(unsigned long carId) const {
    int lo = -1;
    int hi = db->count;
    do {
        int mid = (lo + hi) >> 1;
        const CarColorEntry *e = &db->entries[mid];
        if (e->carId == carId) {
            return e;
        }
        if (e->carId < carId) {
            lo = mid;
        } else {
            hi = mid;
        }
    } while (lo + 1 != hi);
    return 0;
}

const CarColorNameEntry *CarColorDatabase::findColorNameEntry(unsigned int colorId) const {
    CarColorDbHeader *hdr = db;
    const CarColorNameTable *tbl = (const CarColorNameTable *)((const char *)hdr + hdr->colorTableOffset);
    int lo = -1;
    int hi = tbl->count;
    const CarColorNameEntry *entries = tbl->entries;
    do {
        int mid = (lo + hi) >> 1;
        const CarColorNameEntry *e = &entries[mid];
        if (e->colorId == colorId) {
            return e;
        }
        if (e->colorId < colorId) {
            lo = mid;
        } else {
            hi = mid;
        }
    } while (lo + 1 != hi);
    return 0;
}

int CarColorDatabase::getColorCount(unsigned long carId) const {
    const CarColorEntry *e = findCarEntry(carId);
    if (e == 0) {
        return 0;
    }
    return e->count;
}

unsigned int CarColorDatabase::getColorId(unsigned long carId, int index) const {
    const CarColorEntry *e = findCarEntry(carId);
    if (e == 0) {
        return 0xffffffff;
    }
    if (index >= (int)e->count) {
        return 0xffffffff;
    }
    const unsigned int *colors = (const unsigned int *)((const char *)db + db->dataOffset + ((e->dataOffset >> 2) << 2));
    return colors[index];
}

int CarColorDatabase::findColorIndex(unsigned long carId, unsigned int colorId) const {
    const CarColorEntry *e = findCarEntry(carId);
    if (e != 0) {
        const unsigned int *colors = (const unsigned int *)((const char *)db + db->dataOffset + ((e->dataOffset >> 2) << 2));
        for (unsigned int i = 0; i < e->count; i++) {
            if (colors[i] == colorId) {
                return i;
            }
        }
    }
    return -1;
}

const char *CarColorDatabase::getColorName(unsigned int colorId) const {
    const CarColorNameEntry *e = findColorNameEntry(colorId);
    const char *res;
    switch (languageInfo) {
    case 0:
    default:
        res = stringsTableEntryAt(sdb, e->defaultOffset);
        break;
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
        res = stringsTableEntryAt(sdb, e->localizedOffset);
        break;
    }
    return res;
}

CarColorDatabase g_carColorDatabase;
