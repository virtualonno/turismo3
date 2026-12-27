#include "core/garage/parameter_database.h"
#include "core/system/database_io.h"
#include "core/system/pdistd_heap.h"
#include "core/system/virtual_slot.h"
#include "gt3/compiler.h"
#include "gt3/edition_manifest.h"
#include <string.h>
#include "core/system/rtti_runtime.h"

extern "C" void *__tf11CarDataBase();
extern "C" void *__tf15StringsDataBase();
extern "C" void *__tf9DataBlock();
extern "C" void destroyDatabaseView(void *db, int flags);
extern "C" void destroyStringsDatabase(void *db, int flags);
extern "C" void destroyEquipmentDatabase(void *db, int flags);

extern const VirtualSlot equipmentDatabaseDispatch[];
extern const VirtualSlot stringsDatabaseDispatch[];
extern const VirtualSlot databaseViewDispatch[];

__asm__(".comm __ti11CarDataBase,8,8\n"
        ".comm __ti15StringsDataBase,8,8\n"
        ".comm __ti9DataBlock,8,8");

extern int __ti11CarDataBase[2];
extern int __ti15StringsDataBase[2];
extern int __ti9DataBlock[2];

struct StringsDatabaseHeader {
    void *tables;
    void *names;
    void *descriptions;
    unsigned int pad_0x0c;
    unsigned int pad_0x10;
    const VirtualSlot *vtable;
};

struct EquipmentDatabaseHeader {
    void *tables;
    void *names;
    void *descriptions;
    const VirtualSlot *vtable;
};

struct DataTableHeader {
    unsigned short magic;
    unsigned short version;
    unsigned short formatTag;
    unsigned short pad_0x06;
    unsigned short rowCount;
    unsigned short rowStride;
    unsigned int flags;
};

struct StringsTableHeader {
    unsigned int magic;
    unsigned int version;
    unsigned int entryCount;
    unsigned int dataSize;
    unsigned int offsets[1];
};

struct StringsTableHolder {
    StringsTableHeader *header;
};

struct DataBlockView {
    unsigned int word0;
    unsigned int namesPtr;
    unsigned int word8;
    unsigned int flags;
};

struct ParameterDatabaseState {
    void *tables, *names, *descriptions;
};

/* Folds a name of any length into the 64-bit key its record is stored under. */
extern "C" unsigned long carDatabaseKey(const char *name) {
    unsigned long bits = 0;
    int length = strlen(name);
    for (int i = 0; i < length; i++)
        bits += name[i] & 0xff;
    unsigned long key = bits & 0xffff;
    for (int i = 0; i < length; i++) {
        bits = key >> 57;
        key <<= 7;
        key |= bits;
        key += name[i] & 0xff;
    }
    return key;
}

extern "C" char *initializeDatabaseView(char *view) {
    *(char **)(view + 20) = (char *)databaseViewDispatch;
    return view;
}

extern "C" void destroyDatabaseView(void *db, int flags) {
    ((StringsDatabaseHeader *)db)->vtable = databaseViewDispatch;
    if (flags & 1) {
        operator delete(db);
    }
}

extern "C" void *constructStringsDatabase(void *db) {
    ((StringsDatabaseHeader *)db)->vtable = stringsDatabaseDispatch;
    return db;
}

extern "C" void destroyStringsDatabase(void *db, int flags) {
    ((StringsDatabaseHeader *)db)->vtable = stringsDatabaseDispatch;
    if (flags & 1) {
        operator delete(db);
    }
}

void clearEquipmentDatabase(void *);

extern "C" void *constructEquipmentDatabase(void *db) {
    extern const VirtualSlot equipmentDatabaseDispatch[];
    ((EquipmentDatabaseHeader *)db)->vtable = equipmentDatabaseDispatch;
    clearEquipmentDatabase(db);
    return db;
}

extern "C" void destroyEquipmentDatabase(void *db, int flags) {
    extern const VirtualSlot equipmentDatabaseDispatch[];
    ((EquipmentDatabaseHeader *)db)->vtable = equipmentDatabaseDispatch;
    if (flags & 1) {
        operator delete(db);
    }
}

void clearEquipmentDatabase(void *database) {
    memset(database, 0, 16);
    return;
}

extern int languageInfo;

extern "C" void loadParameterTables(void *db);
extern "C" void loadParameterNames(void *db);
extern "C" void loadParameterDescriptions(void *db);

extern "C" void loadParameterDatabase(void *db) {
    loadParameterTables(db);
    loadParameterNames(db);
    loadParameterDescriptions(db);
}

extern "C" void *loadParameterFileBuffer(void *db, const char *path);

// Each release ships its own copy of the three parameter files.
#define PARAMETER_FILE(name) GT3_SELECT_EDITION("database/" name "_us.db", "database/" name ".db", "database/" name "_eu.db")

extern "C" void loadParameterNames(void *db) {
    ParameterDatabaseState *database = (ParameterDatabaseState *)db;
    if (database->names != 0) {
        pdistd::free(database->names);
    }
    database->names = loadParameterFileBuffer(database, PARAMETER_FILE("paramstr"));
}

extern "C" void loadParameterDescriptions(void *db) {
    ParameterDatabaseState *database = (ParameterDatabaseState *)db;
    if (database->descriptions != 0) {
        pdistd::free(database->descriptions);
    }
    database->descriptions = loadParameterFileBuffer(database, PARAMETER_FILE("paramunistr"));
}

int databaseFileSize(const char *path, int inflated, DatabaseIoContext *context);

extern "C" void *loadParameterFileBuffer(void *db, const char *path) {
    int size = (databaseFileSize(path, 1, &databaseIoContext) + 63) & ~63;
    void *buf = pdistd::memalign(64, size);
    if (readDatabaseFile(path, buf, size, 1, &databaseIoContext) == 0) {
        buf = 0;
    }
    return buf;
}

extern "C" int carDatabaseVersion(const void *db);

extern "C" void loadParameterTables(void *db) {
    ParameterDatabaseState *database = (ParameterDatabaseState *)db;
    if (database->tables != 0) {
        pdistd::free(database->tables);
    }
    int size = (databaseFileSize(PARAMETER_FILE("paramdb"), 1, &databaseIoContext) + 63) & ~63;
    void *buf = pdistd::memalign(64, size);
    if (readDatabaseFile(PARAMETER_FILE("paramdb"), buf, size, 1, &databaseIoContext) != 0) {
        database->tables = buf;
        carDatabaseVersion(database);
    }
}

extern const VirtualSlot equipmentDatabaseDispatch[] = {
    { 0, 0, reinterpret_cast<void (*)()>(__tf11CarDataBase) },
    { 0, 0, reinterpret_cast<void (*)()>(destroyEquipmentDatabase) },
};

extern const VirtualSlot stringsDatabaseDispatch[] = {
    { 0, 0, reinterpret_cast<void (*)()>(__tf15StringsDataBase) },
    { 0, 0, reinterpret_cast<void (*)()>(destroyStringsDatabase) },
};

extern const VirtualSlot databaseViewDispatch[] = {
    { 0, 0, reinterpret_cast<void (*)()>(__tf9DataBlock) },
    { 0, 0, reinterpret_cast<void (*)()>(destroyDatabaseView) },
};

extern "C" void *carDatabaseTable(const void *db, int tableIndex) {
    struct Header {
        int magic;
        int pad_0x04;
        unsigned int dataOffset;
        unsigned int offsetMask;
        unsigned int entries[1];
    };
    Header *hdr = *(Header *const *)db;
    unsigned int rel = (hdr->entries[tableIndex] & ~hdr->offsetMask) + hdr->dataOffset;
    return (char *)hdr + rel;
}

extern "C" int carDatabaseVersion(const void *db) {
    return reinterpret_cast<const DataTableHeader *>(carDatabaseTable(db, 0))->formatTag;
}

int copyDatabaseView(void *view, const RegulationDatabase *database) {
    *static_cast<RegulationDatabase *>(view) = *database;
    return 1;
}

extern "C" int findDatabaseKeyIndex(const void *table, unsigned long key);

extern "C" void *findCarDatabaseRecord(const void *db, int tableIndex, unsigned long key) {
    int idx = findDatabaseKeyIndex(carDatabaseTable(db, tableIndex), key);
    if (idx == -1) {
        return 0;
    }
    DataTableHeader *table = reinterpret_cast<DataTableHeader *>(carDatabaseTable(db, tableIndex));
    int stride = table->rowStride;
    char *entries = reinterpret_cast<char *>(table + 1);
    return entries + stride * idx;
}

extern "C" int carDatabaseIndex(const void *db, int tableIndex, unsigned long key) {
    return findDatabaseKeyIndex(carDatabaseTable(db, tableIndex), key);
}

ee_u64 usesHundredfoldCredits(void) {
    return languageInfo == 0;
}

#if GT3_REGION_HIDDEN_CARS
ee_u64 usesUsLanguage(void) {
    return languageInfo == 1;
}

#if !GT3_MULTI_LANGUAGE_BOOT
ee_u64 usesBritishLanguage(void) {
    return languageInfo == 2;
}
#else
ee_u64 usesBritishLanguageEu(const void *) {
    return languageInfo == 2;
}
#endif

unsigned long usesHundredfoldCredits(void);
unsigned long usesUsLanguage(void);

extern "C" int usesPalRegionDatabase(void *db) {
    typedef int (*Fn)(void *);
    if (((Fn)usesUsLanguage)(db) != 0) {
        return 0;
    }
    return ((Fn)usesHundredfoldCredits)(db) == 0;
}
#endif

extern "C" int findDatabaseKeyIndex(const void *table, unsigned long key) {
    const DataTableHeader *hdr = reinterpret_cast<const DataTableHeader *>(table);
    int stride = hdr->rowStride;
    const char *entries = reinterpret_cast<const char *>(hdr + 1);
    int hi = hdr->rowCount;
    int lo = -1;
    do {
        int mid = (lo + hi) >> 1;
        unsigned long cur = *reinterpret_cast<const unsigned long *>(entries + stride * mid);
        if (cur == key) {
            return mid;
        }
        if (cur < key) {
            lo = mid;
        } else {
            hi = mid;
        }
    } while (lo + 1 != hi);
    return -1;
}

extern "C" const char *stringsTableEntryAt(const char *strTable, int index) {
    const StringsTableHeader *t = reinterpret_cast<const StringsTableHeader *>(strTable);
    return strTable + t->offsets[index] + 2;
}

extern "C" int stringsTableEntryLength(const char *strTable, int index) {
    const StringsTableHeader *t = reinterpret_cast<const StringsTableHeader *>(strTable);
    const unsigned short *entryLen = reinterpret_cast<const unsigned short *>(strTable + t->offsets[index]);
    return *entryLen;
}

extern "C" void destroyGlobalRegulationDatabase(void) {
    destroyEquipmentDatabase(&g_regulationDatabase, 2);
}

extern "C" unsigned char g_regulationDatabaseBytes[16] __asm__("g_regulationDatabase");
extern "C" unsigned char g_regulationDatabaseBytes[16] __attribute__((aligned(8), section(".data"))) = { 0 };

extern "C" void initGlobalRegulationDatabase(void) {
    constructEquipmentDatabase(&g_regulationDatabase);
}

extern "C" void coreEmptyHookTwelve(void) {
}

ee_u64 stringsTableEntryOffset(unsigned int param_0, unsigned int param_1) {
    return (int)reinterpret_cast<StringsTableHolder *>(param_0)->header->offsets[param_1];
}

ee_u64 stringsTableDataSize(unsigned int param_0) {
    return (int)reinterpret_cast<StringsTableHolder *>(param_0)->header->dataSize;
}

ee_u64 stringsTableEntryCount(unsigned int param_0) {
    return (int)reinterpret_cast<StringsTableHolder *>(param_0)->header->entryCount;
}

extern "C" int carDatabaseDescriptionLength(void *db, int index) {
    const char *table = reinterpret_cast<const char *>(reinterpret_cast<ParameterDatabaseState *>(db)->descriptions);
    return stringsTableEntryLength(table, index);
}

extern "C" const char *carDatabaseDescriptionAt(void *db, int index) {
    const char *table = reinterpret_cast<const char *>(reinterpret_cast<ParameterDatabaseState *>(db)->descriptions);
    return stringsTableEntryAt(table, index);
}

extern "C" int carDatabaseNameLength(void *db, int index) {
    const char *table = reinterpret_cast<const char *>(reinterpret_cast<ParameterDatabaseState *>(db)->names);
    return stringsTableEntryLength(table, index);
}

extern "C" const char *carDatabaseNameAt(void *db, int index) {
    const char *table = reinterpret_cast<const char *>(reinterpret_cast<ParameterDatabaseState *>(db)->names);
    return stringsTableEntryAt(table, index);
}

ee_u64 carDatabaseHeaderWord(unsigned int param_0) {
    return (int)reinterpret_cast<StringsTableHolder *>(param_0)->header->version;
}

extern "C" int carDatabaseFindByName(void *db, int tableIndex, const char *name) {
    void *table = carDatabaseTable(db, tableIndex);
    unsigned long id = carDatabaseKey(name);
    return findDatabaseKeyIndex(table, id);
}

extern "C" int carDatabaseFindByKey(void *db, int tableIndex, unsigned long key) {
    return findDatabaseKeyIndex(carDatabaseTable(db, tableIndex), key);
}

extern "C" void *carDatabaseRecordAt(void *db, int tableIndex, int index) {
    DataTableHeader *table = reinterpret_cast<DataTableHeader *>(carDatabaseTable(db, tableIndex));
    int stride = table->rowStride;
    char *entries = reinterpret_cast<char *>(table + 1);
    return entries + stride * index;
}

extern "C" int carDatabaseTableCount(void *db, int tableIndex) {
    return reinterpret_cast<const DataTableHeader *>(carDatabaseTable(db, tableIndex))->rowCount;
}

extern "C" void *__tf11CarDataBase() {
    if (!__ti11CarDataBase[0]) {
        __rtti_user(__ti11CarDataBase, "11CarDataBase");
    }
    return __ti11CarDataBase;
}

ee_u64 dataBlockFlags(unsigned int param_0) {
    return (int)reinterpret_cast<const DataBlockView *>(param_0)->flags;
}

ee_u64 dataBlockNamesPtr(unsigned int param_0) {
    return (int)reinterpret_cast<const DataBlockView *>(param_0)->namesPtr;
}

extern "C" int stringsTableCharCount(const char *strTable, int index) {
    int len = stringsTableEntryLength(strTable, index);
    int elemSize = reinterpret_cast<const DataTableHeader *>(strTable)->rowCount;
    return len / elemSize;
}

extern "C" void coreEmptyHookThirteen(void) {
}

extern "C" void *__tf15StringsDataBase() {
    if (!__ti15StringsDataBase[0]) {
        __rtti_user(__ti15StringsDataBase, "15StringsDataBase");
    }
    return __ti15StringsDataBase;
}

extern "C" void *dataTableRecordAt(void *table, int index) {
    DataTableHeader *hdr = reinterpret_cast<DataTableHeader *>(table);
    int stride = hdr->rowStride;
    char *entries = reinterpret_cast<char *>(hdr + 1);
    return entries + stride * index;
}

ee_u64 dataTableRowCount(unsigned int param_0) {
    return reinterpret_cast<const DataTableHeader *>(param_0)->rowCount;
}

ee_u64 dataTableRowStride(unsigned int param_0) {
    return reinterpret_cast<const DataTableHeader *>(param_0)->rowStride;
}

ee_u64 dataTableElementStride(unsigned int param_0) {
    return reinterpret_cast<const DataTableHeader *>(param_0)->rowStride;
}

ee_u64 dataTableHeaderWord12(unsigned int param_0) {
    return (int)reinterpret_cast<const DataTableHeader *>(param_0)->flags;
}

ee_u64 dataTableFormatTag(unsigned int param_0) {
    return reinterpret_cast<const DataTableHeader *>(param_0)->formatTag;
}

extern "C" void coreEmptyHookFourteen(void) {
}

extern "C" void *__tf9DataBlock() {
    if (!__ti9DataBlock[0]) {
        __rtti_user(__ti9DataBlock, "9DataBlock");
    }
    return __ti9DataBlock;
}
