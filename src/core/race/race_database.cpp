#include "core/garage/car_part_records.h"
#include "core/garage/database_io.h"
#include "core/garage/parameter_database.h"
#include "core/race/race_database.h"
#include "core/race/race_entry.h"
#include "core/system/pdistd_print_format.h"
#include "core/system/virtual_slot.h"
#include "gt3/compiler.h"
#include "gt3/edition.h"
#include "core/system/rtti_runtime.h"

struct RegulationDatabase;
extern RegulationDatabase g_regulationDatabase;
extern int copyDatabaseView(void *view, const RegulationDatabase *database);
extern unsigned long usesHundredfoldCredits();

__asm__(".comm __ti12RaceDataBase,12,8");

extern "C" {
void *constructEquipmentDatabase(void *db);
void destroyEquipmentDatabase(void *db, int flags);
void constructCarEquipments(void *);
void destroyCarEquipments(void *equipments, int flags);
int loadPresetParts(EntryCarSpec *car, const CarPresetRecord *preset);
void applyPresetSettings(EntryCarSpec *car, const CarPresetRecord *preset);
void *rtti_tf_CarDataBase(void) __asm__("__tf11CarDataBase");
extern int rtti_ti_CarDataBase[2] __asm__("__ti11CarDataBase");
extern int __ti12RaceDataBase[3];
}

struct RaceDbBase {
    void *tables;
    const char *names;
    const char *descriptions;
    const void *ops;
    RaceDbBase() { constructEquipmentDatabase(this); }
    ~RaceDbBase() { destroyEquipmentDatabase(this, 0); }
};

extern "C" {
void *rtti_tf_RaceDataBase(void) __asm__("__tf12RaceDataBase");
void destroyRaceDataBase(RaceDbBase *base, int flags) __asm__("_$_12RaceDataBase");
}

struct RaceDataBaseDispatchBlock {
    VirtualSlot slots[2];
    char rttiRaceDataBase[16];
};

extern const RaceDataBaseDispatchBlock raceDatabaseTable __asm__("_vt$12RaceDataBase") __attribute__((aligned(8))) = {
    {
        { 0, 0, reinterpret_cast<void (*)()>(rtti_tf_RaceDataBase) },
        { 0, 0, reinterpret_cast<void (*)()>(destroyRaceDataBase) },
    },
    "12RaceDataBase",
};

void clearRaceSelection(RaceDatabaseView *db);

static signed char g_racePoints[6] = { 10, 6, 4, 3, 2, 1 };

struct RaceDatabaseViewInit : RaceDbBase {
    unsigned char tail[0x30 - 0x10];
    RaceDatabaseViewInit() __asm__("__12RaceDataBase");
};

RaceDatabaseViewInit::RaceDatabaseViewInit() : RaceDbBase() {
    const void *v = &raceDatabaseTable;
    ops = v;
    clearRaceSelection(reinterpret_cast<RaceDatabaseView *>(this));
    copyDatabaseView(this, &g_regulationDatabase);
}

extern "C" void destroyRaceDataBase(RaceDbBase *base, int flags) __asm__("_$_12RaceDataBase");
extern "C" void destroyRaceDataBase(RaceDbBase *base, int flags) {
    base->ops = &raceDatabaseTable;
    destroyEquipmentDatabase(base, flags);
}

void clearRaceSelection(RaceDatabaseView *db) {
    db->raceId = 0;
    db->categoryId = 0;
    db->race = 0;
}

int selectRace(RaceDatabaseView *db, unsigned long key) {
    RaceRecord *race = static_cast<RaceRecord *>(findCarDatabaseRecord(db, 32, key));
    if (!race)
        return 0;
    db->raceId = key;
    db->race = race;
    db->categoryId = race->category;
    return 1;
}

void setRaceCategoryId(unsigned int param_0, ee_u64 param_1) {
    *(ee_u64 *)(unsigned char *)(param_0 + 32) = param_1;
    return;
}

struct RaceCategoryLookupView {
    unsigned char reservedA[24];
    unsigned int raceRecord;
    unsigned char reservedB[4];
    unsigned long long categoryId;
};

ee_u64 raceCategoryId(unsigned int param_0) {
    struct RaceCategoryLookupView *val_1;
    ee_u64 val_2;

    val_1 = (struct RaceCategoryLookupView *)param_0;
    val_2 = val_1->categoryId;
    if (val_2 == 0) {
        return *(ee_u64 *)(unsigned char *)(val_1->raceRecord + 8);
    }
    return val_2;
}

#if GT3_US_HIDDEN_CAR_GRID
ee_u64 racePresetCarId(unsigned int param_0, unsigned int param_1) {
    return *(ee_u64 *)(*(unsigned char * *)(unsigned char *)(param_0 + 24) + (param_1 << 3) + 16);
}
#elif GT3_MULTI_LANGUAGE_BOOT
ee_u64 racePresetCarIdEu(unsigned int param_0, unsigned int param_1) {
    return *(ee_u64 *)(*(unsigned char * *)(unsigned char *)(param_0 + 24) + (param_1 << 3) + 16);
}
#endif

int raceSettingCount(const RaceDatabaseView *db) {
    const unsigned long *keys = (const unsigned long *)db->race->settings;
    unsigned long empty = carDatabaseKey("-");
    int i;
    for (i = 0; i < 32; ++i)
        if (keys[i] == empty) break;
    return i;
}

struct PresetList {
    unsigned long header[2];
    unsigned long keys[32];
    unsigned colors[32];
};

struct PresetCatalog {
    char database[24];
    PresetList *list;
};

extern "C" int loadCatalogPreset(PresetCatalog *catalog, int index, EntryCarSpec *car) {
    CarPresetRecord *preset = (CarPresetRecord *)findCarDatabaseRecord(
        catalog, PART_TABLE_OPPONENT, catalog->list->keys[index]);
    if (!preset || !loadPresetParts(car, preset)) return 0;
    car->setColorId(catalog->list->colors[index]);
    applyPresetSettings(car, preset);
    car->selected = EntrySelected;
    return 1;
}

ee_u64 racePresetCarColor(unsigned int param_0, unsigned int param_1) {
    return (int)*(unsigned int *)(*(unsigned char * *)(unsigned char *)(param_0 + 24) + (param_1 << 2) + 272);
}

struct RacePayouts {
    unsigned char header[24];
    struct Race {
        unsigned long id, category;
        unsigned long opponents[6];
        unsigned char settings[404];
        unsigned short prizes[8];
    } *race;
};

unsigned long raceOpponentCarId(RaceDatabaseView *db, int index) {
    const unsigned long *race = ((RacePayouts *)db)->race->opponents;
    const unsigned long *opponent = (const unsigned long *)findCarDatabaseRecord(db, 31, race[index]);
    const unsigned long *body = (const unsigned long *)findCarDatabaseRecord(db, 5, opponent[7]);
    return body[3];
}

struct RaceCarList {
    unsigned long id, cars[32];
};

int raceCarCount(const RaceDatabaseView *db) {
    if (db->race->flags == carDatabaseKey("-")) return 0;
    RaceCarList *list = (RaceCarList *)findCarDatabaseRecord(&g_regulationDatabase, 33, db->race->flags);
    int i;
    for (i = 0; i < 32; ++i)
        if (list->cars[i] == carDatabaseKey("-----")) break;
    return i;
}

struct PrizeCarEquipment {
    unsigned char data[488];
    PrizeCarEquipment() { constructCarEquipments(this); }
    ~PrizeCarEquipment() { destroyCarEquipments(this, 2); }
};

const char *racePrizeCarModel(const RaceDatabaseView *db, int index) {
    if (db->race->flags == carDatabaseKey("-"))
        return 0;
    RaceCarList *list = (RaceCarList *)findCarDatabaseRecord(&g_regulationDatabase, 33, db->race->flags);
    const unsigned long *cars = list->cars;
    const unsigned long *carId = cars + index;
    PrizeCarEquipment car;
    reinterpret_cast<EntryCarSpec *>(&car)->setCarId(*carId);
    return reinterpret_cast<const EntryCarSpec *>(&car)->modelId();
}

void formatRacePrizeCar(const RaceDatabaseView *db, char *out, int index) {
    if (db->race->flags == carDatabaseKey("-")) {
        *out = 0;
        return;
    }
    RaceCarList *list = (RaceCarList *)findCarDatabaseRecord(&g_regulationDatabase, 33, db->race->flags);
    const unsigned long *cars = list->cars;
    const unsigned long *carId = cars + index;
    PrizeCarEquipment car;
    reinterpret_cast<EntryCarSpec *>(&car)->setCarId(*carId);
    pdistd::sprintf(out, "%s %s",
        reinterpret_cast<const EntryCarSpec *>(&car)->modelId(),
        reinterpret_cast<const EntryCarSpec *>(&car)->specLabel());
}

#define FIND_PRIZE_LIST(list, database, id) do { \
        (list) = (RaceCarList *)findCarDatabaseRecord((database), 33, (id)); \
    } while (0)

unsigned long racePrizeCarId(const RaceDatabaseView *db, int index) {
    if (db->race->flags == carDatabaseKey("-")) return 0;
    unsigned long id = db->race->flags;
    RegulationDatabase *database = &g_regulationDatabase;
    RaceCarList *list;
    FIND_PRIZE_LIST(list, database, id);
    return list->cars[index];
}

#undef FIND_PRIZE_LIST

int getRacePrizeMoney(RaceDatabaseView *db, int place) {
    int amount = ((RacePayouts *)db)->race->prizes[place] * 100;
    if (reinterpret_cast<int (*)(void *)>(usesHundredfoldCredits)(db))
        amount *= 100;
    return amount;
}

static inline RaceCategoryRecord *categoryRecord(RaceDatabaseView *db, unsigned long key) {
    return static_cast<RaceCategoryRecord *>(findCarDatabaseRecord(db, 34, key));
}

int raceCategoryType(RaceDatabaseView *db, unsigned long key) {
    return categoryRecord(db, key)->type;
}

const char *raceCategoryName(RaceDatabaseView *db, unsigned long key) {
    RaceCategoryRecord *category = categoryRecord(db, key);
    return stringsTableEntryAt(db->names, category->name);
}

const char *raceCategoryDescription(RaceDatabaseView *db, unsigned long key) {
    RaceCategoryRecord *category = categoryRecord(db, key);
    if (!category)
        return 0;
    return stringsTableEntryAt(db->descriptions, category->description);
}

const char *raceLabel(RaceDatabaseView *db, unsigned long key) {
    RaceCategoryRecord *category = categoryRecord(db, key);
    return stringsTableEntryAt(db->names, category->label);
}

int racePoints(const RaceDatabaseView *, int index) {
    return g_racePoints[index];
}

const char *currentRaceLabel(RaceDatabaseView *db) {
    return raceLabel(db, db->raceId);
}

const char *currentCategoryDescription(RaceDatabaseView *db) {
    return raceCategoryDescription(db, db->categoryId);
}

const char *currentCategoryName(RaceDatabaseView *db) {
    return raceCategoryName(db, db->categoryId);
}

int thirdTargetTime(const RaceDatabaseView *db) {
    return db->race->targets[2].minutes * 60000 + db->race->targets[2].seconds * 1000
        + db->race->targets[2].milliseconds;
}

int secondTargetTime(const RaceDatabaseView *db) {
    return db->race->targets[1].minutes * 60000 + db->race->targets[1].seconds * 1000
        + db->race->targets[1].milliseconds;
}

int firstTargetTime(const RaceDatabaseView *db) {
    return db->race->targets[0].minutes * 60000 + db->race->targets[0].seconds * 1000
        + db->race->targets[0].milliseconds;
}

ee_u64 raceRecordByte410(unsigned int param_0) {
    return *(unsigned char *)(*(unsigned char * *)(unsigned char *)(param_0 + 24) + 410);
}

ee_u64 raceRecordShort486(unsigned int param_0) {
    return *(unsigned short *)(*(unsigned char * *)(unsigned char *)(param_0 + 24) + 486);
}

ee_u64 raceRecordByte484(unsigned int param_0) {
    return *(unsigned char *)(*(unsigned char * *)(unsigned char *)(param_0 + 24) + 484);
}

ee_u64 raceRecordByte467(unsigned int param_0) {
    return *(unsigned char *)(*(unsigned char * *)(unsigned char *)(param_0 + 24) + 467);
}

int getRaceBonus(RaceDatabaseView *db) {
    int amount = ((RacePayouts *)db)->race->prizes[7] * 100;
    if (reinterpret_cast<int (*)(void *)>(usesHundredfoldCredits)(db))
        amount *= 100;
    return amount;
}

ee_u64 raceRecordByte466(unsigned int param_0) {
    return *(unsigned char *)(*(unsigned char * *)(unsigned char *)(param_0 + 24) + 466);
}

ee_u64 raceRecordByte501(unsigned int param_0) {
    return *(unsigned char *)(*(unsigned char * *)(unsigned char *)(param_0 + 24) + 501);
}

ee_u64 raceRecordByte500(unsigned int param_0) {
    return *(unsigned char *)(*(unsigned char * *)(unsigned char *)(param_0 + 24) + 500);
}

ee_u64 raceRecordDefaultZero(void) {
    return 0;
}

ee_u64 raceRecordByte502(unsigned int param_0) {
    return *(unsigned char *)(*(unsigned char * *)(unsigned char *)(param_0 + 24) + 502);
}

int raceFlags(const RaceDatabaseView *db) {
    return db->race->flags;
}

ee_u64 raceRecordByte481(unsigned int param_0) {
    return *(unsigned char *)(*(unsigned char * *)(unsigned char *)(param_0 + 24) + 481);
}

ee_u64 raceRecordByte480(unsigned int param_0) {
    return *(unsigned char *)(*(unsigned char * *)(unsigned char *)(param_0 + 24) + 480);
}

ee_u64 raceRecordCondByte451(unsigned int param_0) {
    return *(unsigned char *)(*(unsigned char * *)(unsigned char *)(param_0 + 24) + 451);
}

ee_u64 raceRecordCondByte450(unsigned int param_0) {
    return *(unsigned char *)(*(unsigned char * *)(unsigned char *)(param_0 + 24) + 450);
}

ee_u64 raceRecordCondByte449(unsigned int param_0) {
    return *(unsigned char *)(*(unsigned char * *)(unsigned char *)(param_0 + 24) + 449);
}

ee_u64 raceRecordCondByte448(unsigned int param_0) {
    return *(unsigned char *)(*(unsigned char * *)(unsigned char *)(param_0 + 24) + 448);
}

ee_u64 raceRecordCondByte447(unsigned int param_0) {
    return *(unsigned char *)(*(unsigned char * *)(unsigned char *)(param_0 + 24) + 447);
}

ee_u64 raceRecordCondByte446(unsigned int param_0) {
    return *(unsigned char *)(*(unsigned char * *)(unsigned char *)(param_0 + 24) + 446);
}

ee_u64 raceRecordCondByte445(unsigned int param_0) {
    return *(unsigned char *)(*(unsigned char * *)(unsigned char *)(param_0 + 24) + 445);
}

ee_u64 raceRecordCondByte444(unsigned int param_0) {
    return *(unsigned char *)(*(unsigned char * *)(unsigned char *)(param_0 + 24) + 444);
}

ee_u64 raceRecordCondByte443(unsigned int param_0) {
    return *(unsigned char *)(*(unsigned char * *)(unsigned char *)(param_0 + 24) + 443);
}

ee_u64 raceRecordCondByte442(unsigned int param_0) {
    return *(unsigned char *)(*(unsigned char * *)(unsigned char *)(param_0 + 24) + 442);
}

ee_u64 raceRecordCondByte441(unsigned int param_0) {
    return *(unsigned char *)(*(unsigned char * *)(unsigned char *)(param_0 + 24) + 441);
}

ee_u64 raceRecordCondByte440(unsigned int param_0) {
    return *(unsigned char *)(*(unsigned char * *)(unsigned char *)(param_0 + 24) + 440);
}

ee_u64 raceRecordCondByte439(unsigned int param_0) {
    return *(unsigned char *)(*(unsigned char * *)(unsigned char *)(param_0 + 24) + 439);
}

ee_u64 raceRecordCondByte438(unsigned int param_0) {
    return *(unsigned char *)(*(unsigned char * *)(unsigned char *)(param_0 + 24) + 438);
}

ee_u64 raceRecordCondByte436(unsigned int param_0) {
    return *(unsigned char *)(*(unsigned char * *)(unsigned char *)(param_0 + 24) + 436);
}

ee_u64 raceRecordCondByte423(unsigned int param_0) {
    return *(unsigned char *)(*(unsigned char * *)(unsigned char *)(param_0 + 24) + 423);
}

ee_u64 raceRecordCondByte422(unsigned int param_0) {
    return *(unsigned char *)(*(unsigned char * *)(unsigned char *)(param_0 + 24) + 422);
}

ee_u64 raceRecordCondByte421(unsigned int param_0) {
    return *(unsigned char *)(*(unsigned char * *)(unsigned char *)(param_0 + 24) + 421);
}

ee_u64 raceRecordCondByte420(unsigned int param_0) {
    return *(unsigned char *)(*(unsigned char * *)(unsigned char *)(param_0 + 24) + 420);
}

ee_u64 raceRecordCondByte427(unsigned int param_0) {
    return *(unsigned char *)(*(unsigned char * *)(unsigned char *)(param_0 + 24) + 427);
}

ee_u64 raceRecordCondByte426(unsigned int param_0) {
    return *(unsigned char *)(*(unsigned char * *)(unsigned char *)(param_0 + 24) + 426);
}

ee_u64 raceRecordCondByte425(unsigned int param_0) {
    return *(unsigned char *)(*(unsigned char * *)(unsigned char *)(param_0 + 24) + 425);
}

ee_u64 raceRecordCondByte424(unsigned int param_0) {
    return *(unsigned char *)(*(unsigned char * *)(unsigned char *)(param_0 + 24) + 424);
}

ee_u64 raceRecordCondByte435(unsigned int param_0) {
    return *(unsigned char *)(*(unsigned char * *)(unsigned char *)(param_0 + 24) + 435);
}

ee_u64 raceRecordCondByte434(unsigned int param_0) {
    return *(unsigned char *)(*(unsigned char * *)(unsigned char *)(param_0 + 24) + 434);
}

ee_u64 raceRecordCondByte433(unsigned int param_0) {
    return *(unsigned char *)(*(unsigned char * *)(unsigned char *)(param_0 + 24) + 433);
}

ee_u64 raceRecordCondByte432(unsigned int param_0) {
    return *(unsigned char *)(*(unsigned char * *)(unsigned char *)(param_0 + 24) + 432);
}

ee_u64 raceRecordCondByte431(unsigned int param_0) {
    return *(unsigned char *)(*(unsigned char * *)(unsigned char *)(param_0 + 24) + 431);
}

ee_u64 raceRecordCondByte430(unsigned int param_0) {
    return *(unsigned char *)(*(unsigned char * *)(unsigned char *)(param_0 + 24) + 430);
}

ee_u64 raceRecordCondByte429(unsigned int param_0) {
    return *(unsigned char *)(*(unsigned char * *)(unsigned char *)(param_0 + 24) + 429);
}

ee_u64 raceRecordCondByte428(unsigned int param_0) {
    return *(unsigned char *)(*(unsigned char * *)(unsigned char *)(param_0 + 24) + 428);
}

ee_u64 raceRecordCondByte419(unsigned int param_0) {
    return *(unsigned char *)(*(unsigned char * *)(unsigned char *)(param_0 + 24) + 419);
}

ee_u64 raceRecordCondByte418(unsigned int param_0) {
    return *(unsigned char *)(*(unsigned char * *)(unsigned char *)(param_0 + 24) + 418);
}

ee_u64 raceRecordCondByte417(unsigned int param_0) {
    return *(unsigned char *)(*(unsigned char * *)(unsigned char *)(param_0 + 24) + 417);
}

ee_u64 raceRecordCondByte416(unsigned int param_0) {
    return *(unsigned char *)(*(unsigned char * *)(unsigned char *)(param_0 + 24) + 416);
}

ee_u64 raceRecordCondByte415(unsigned int param_0) {
    return *(unsigned char *)(*(unsigned char * *)(unsigned char *)(param_0 + 24) + 415);
}

ee_u64 raceRecordCondByte414(unsigned int param_0) {
    return *(unsigned char *)(*(unsigned char * *)(unsigned char *)(param_0 + 24) + 414);
}

ee_u64 raceRecordCondByte413(unsigned int param_0) {
    return *(unsigned char *)(*(unsigned char * *)(unsigned char *)(param_0 + 24) + 413);
}

ee_u64 raceRecordCondByte412(unsigned int param_0) {
    return *(unsigned char *)(*(unsigned char * *)(unsigned char *)(param_0 + 24) + 412);
}

ee_u64 raceRecordCondByte411(unsigned int param_0) {
    return *(unsigned char *)(*(unsigned char * *)(unsigned char *)(param_0 + 24) + 411);
}

ee_u64 raceRecordCondByte408(unsigned int param_0) {
    return *(unsigned char *)(*(unsigned char * *)(unsigned char *)(param_0 + 24) + 408);
}

ee_u64 raceRecordCondByte409(unsigned int param_0) {
    return *(unsigned char *)(*(unsigned char * *)(unsigned char *)(param_0 + 24) + 409);
}

ee_u64 raceRecordByte499(unsigned int param_0) {
    return *(unsigned char *)(*(unsigned char * *)(unsigned char *)(param_0 + 24) + 499);
}

ee_u64 raceRecordByte498(unsigned int param_0) {
    return *(unsigned char *)(*(unsigned char * *)(unsigned char *)(param_0 + 24) + 498);
}

ee_u64 raceRecordPrizeCarId(unsigned int param_0) {
    return *(ee_u64 *)(*(unsigned char * *)(unsigned char *)(param_0 + 24) + 488);
}

ee_u64 raceRecordByte485(unsigned int param_0) {
    return *(unsigned char *)(*(unsigned char * *)(unsigned char *)(param_0 + 24) + 485);
}

ee_u64 raceRecordCondByte437(unsigned int param_0) {
    return *(unsigned char *)(*(unsigned char * *)(unsigned char *)(param_0 + 24) + 437);
}

int currentCategoryType(RaceDatabaseView *db) {
    return raceCategoryType(db, db->categoryId);
}

ee_u64 raceDatabaseHasBonus(unsigned int param_0) {
    return getRaceBonus((RaceDatabaseView *)param_0) != 0;
}

extern "C" void *rtti_tf_RaceDataBase(void) {
    if (!__ti12RaceDataBase[0]) {
        rtti_tf_CarDataBase();
        __rtti_si(__ti12RaceDataBase, raceDatabaseTable.rttiRaceDataBase, rtti_ti_CarDataBase);
    }
    return __ti12RaceDataBase;
}
