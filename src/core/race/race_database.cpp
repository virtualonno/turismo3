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

void setRaceCategoryId(unsigned int db, ee_u64 key) {
    reinterpret_cast<RaceDatabaseView *>(db)->categoryId = key;
}

ee_u64 raceCategoryId(unsigned int db) {
    const RaceDatabaseView *view = reinterpret_cast<const RaceDatabaseView *>(db);
    ee_u64 category = view->categoryId;
    if (category == 0) {
        return view->race->category;
    }
    return category;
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

#if GT3_US_HIDDEN_CAR_GRID
ee_u64 racePresetCarId(unsigned int db, unsigned int index) {
    return reinterpret_cast<const PresetCatalog *>(db)->list->keys[index];
}
#elif GT3_MULTI_LANGUAGE_BOOT
ee_u64 racePresetCarIdEu(unsigned int db, unsigned int index) {
    return reinterpret_cast<const PresetCatalog *>(db)->list->keys[index];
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

extern "C" int loadCatalogPreset(PresetCatalog *catalog, int index, EntryCarSpec *car) {
    CarPresetRecord *preset = (CarPresetRecord *)findCarDatabaseRecord(
        catalog, PART_TABLE_OPPONENT, catalog->list->keys[index]);
    if (!preset || !loadPresetParts(car, preset)) return 0;
    car->setColorId(catalog->list->colors[index]);
    applyPresetSettings(car, preset);
    car->selected = EntrySelected;
    return 1;
}

ee_u64 racePresetCarColor(unsigned int info, unsigned int index) {
    return (int)reinterpret_cast<const PresetCatalog *>(info)->list->colors[index];
}

struct RaceRecordDetails {
    RaceRecord base;
    unsigned char reserved[2];
    unsigned char raceType;
    unsigned char entryRule;      // offset 467; uncalled getter, role unconfirmed
    unsigned short prizes[6];
    unsigned char payoutMeta[2];  // offsets 480..481; uncalled getters, role unconfirmed
    unsigned short bonusPrize;
    unsigned char rankMeta;       // offset 484; uncalled getter, role unconfirmed
    unsigned char rank;
    unsigned short prizeMeta;     // offsets 486..487; uncalled getter, role unconfirmed
    unsigned long prizeCarId;
    unsigned short raceName;
    unsigned char regulationMeta[2]; // offsets 498..499; uncalled getters, role unconfirmed
    unsigned char tuning;
    unsigned char aspiration;
    unsigned char drivetrain;
};

static inline const RaceRecordDetails *raceDetails(unsigned int db) {
    return reinterpret_cast<const RaceRecordDetails *>(
        reinterpret_cast<const RaceDatabaseView *>(db)->race);
}

unsigned long raceOpponentCarId(RaceDatabaseView *db, int index) {
    const unsigned long *race = reinterpret_cast<const PresetList *>(db->race)->keys;
    const unsigned long *opponent = (const unsigned long *)findCarDatabaseRecord(db, 31, race[index]);
    const unsigned long *body = (const unsigned long *)findCarDatabaseRecord(db, 5, opponent[7]);
    return body[3];
}

struct RacePrizeCarList {
    unsigned long id, cars[32];
};

int raceCarCount(const RaceDatabaseView *db) {
    if (db->race->flags == carDatabaseKey("-")) return 0;
    RacePrizeCarList *list = (RacePrizeCarList *)findCarDatabaseRecord(&g_regulationDatabase, 33, db->race->flags);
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
    RacePrizeCarList *list = (RacePrizeCarList *)findCarDatabaseRecord(&g_regulationDatabase, 33, db->race->flags);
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
    RacePrizeCarList *list = (RacePrizeCarList *)findCarDatabaseRecord(&g_regulationDatabase, 33, db->race->flags);
    const unsigned long *cars = list->cars;
    const unsigned long *carId = cars + index;
    PrizeCarEquipment car;
    reinterpret_cast<EntryCarSpec *>(&car)->setCarId(*carId);
    pdistd::sprintf(out, "%s %s",
        reinterpret_cast<const EntryCarSpec *>(&car)->modelId(),
        reinterpret_cast<const EntryCarSpec *>(&car)->specLabel());
}

#define FIND_PRIZE_LIST(list, database, id) do { \
        (list) = (RacePrizeCarList *)findCarDatabaseRecord((database), 33, (id)); \
    } while (0)

unsigned long racePrizeCarId(const RaceDatabaseView *db, int index) {
    if (db->race->flags == carDatabaseKey("-")) return 0;
    unsigned long id = db->race->flags;
    RegulationDatabase *database = &g_regulationDatabase;
    RacePrizeCarList *list;
    FIND_PRIZE_LIST(list, database, id);
    return list->cars[index];
}

#undef FIND_PRIZE_LIST

int getRacePrizeMoney(RaceDatabaseView *db, int place) {
    int amount = reinterpret_cast<const RaceRecordDetails *>(db->race)->prizes[place] * 100;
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

ee_u64 raceRecordByte410(unsigned int db) {
    return raceDetails(db)->base.conditions[2];
}

ee_u64 raceRecordShort486(unsigned int db) {
    return raceDetails(db)->prizeMeta;
}

ee_u64 raceRecordByte484(unsigned int db) {
    return raceDetails(db)->rankMeta;
}

ee_u64 raceRecordByte467(unsigned int db) {
    return raceDetails(db)->entryRule;
}

int getRaceBonus(RaceDatabaseView *db) {
    int amount = reinterpret_cast<const RaceRecordDetails *>(db->race)->bonusPrize * 100;
    if (reinterpret_cast<int (*)(void *)>(usesHundredfoldCredits)(db))
        amount *= 100;
    return amount;
}

ee_u64 raceRecordByte466(unsigned int db) {
    return raceDetails(db)->raceType;
}

ee_u64 raceRecordByte501(unsigned int db) {
    return raceDetails(db)->aspiration;
}

ee_u64 raceRecordByte500(unsigned int db) {
    return raceDetails(db)->tuning;
}

ee_u64 raceRecordDefaultZero(void) {
    return 0;
}

ee_u64 raceRecordByte502(unsigned int db) {
    return raceDetails(db)->drivetrain;
}

int raceFlags(const RaceDatabaseView *db) {
    return db->race->flags;
}

ee_u64 raceRecordByte481(unsigned int db) {
    return raceDetails(db)->payoutMeta[1];
}

ee_u64 raceRecordByte480(unsigned int db) {
    return raceDetails(db)->payoutMeta[0];
}

ee_u64 raceRecordCondByte451(unsigned int db) {
    return raceDetails(db)->base.conditions[43];
}

ee_u64 raceRecordCondByte450(unsigned int db) {
    return raceDetails(db)->base.conditions[42];
}

ee_u64 raceRecordCondByte449(unsigned int db) {
    return raceDetails(db)->base.conditions[41];
}

ee_u64 raceRecordCondByte448(unsigned int db) {
    return raceDetails(db)->base.conditions[40];
}

ee_u64 raceRecordCondByte447(unsigned int db) {
    return raceDetails(db)->base.conditions[39];
}

ee_u64 raceRecordCondByte446(unsigned int db) {
    return raceDetails(db)->base.conditions[38];
}

ee_u64 raceRecordCondByte445(unsigned int db) {
    return raceDetails(db)->base.conditions[37];
}

ee_u64 raceRecordCondByte444(unsigned int db) {
    return raceDetails(db)->base.conditions[36];
}

ee_u64 raceRecordCondByte443(unsigned int db) {
    return raceDetails(db)->base.conditions[35];
}

ee_u64 raceRecordCondByte442(unsigned int db) {
    return raceDetails(db)->base.conditions[34];
}

ee_u64 raceRecordCondByte441(unsigned int db) {
    return raceDetails(db)->base.conditions[33];
}

ee_u64 raceRecordCondByte440(unsigned int db) {
    return raceDetails(db)->base.conditions[32];
}

ee_u64 raceRecordCondByte439(unsigned int db) {
    return raceDetails(db)->base.conditions[31];
}

ee_u64 raceRecordCondByte438(unsigned int db) {
    return raceDetails(db)->base.conditions[30];
}

ee_u64 raceRecordCondByte436(unsigned int db) {
    return raceDetails(db)->base.conditions[28];
}

ee_u64 raceRecordCondByte423(unsigned int db) {
    return raceDetails(db)->base.conditions[15];
}

ee_u64 raceRecordCondByte422(unsigned int db) {
    return raceDetails(db)->base.conditions[14];
}

ee_u64 raceRecordCondByte421(unsigned int db) {
    return raceDetails(db)->base.conditions[13];
}

ee_u64 raceRecordCondByte420(unsigned int db) {
    return raceDetails(db)->base.conditions[12];
}

ee_u64 raceRecordCondByte427(unsigned int db) {
    return raceDetails(db)->base.conditions[19];
}

ee_u64 raceRecordCondByte426(unsigned int db) {
    return raceDetails(db)->base.conditions[18];
}

ee_u64 raceRecordCondByte425(unsigned int db) {
    return raceDetails(db)->base.conditions[17];
}

ee_u64 raceRecordCondByte424(unsigned int db) {
    return raceDetails(db)->base.conditions[16];
}

ee_u64 raceRecordCondByte435(unsigned int db) {
    return raceDetails(db)->base.conditions[27];
}

ee_u64 raceRecordCondByte434(unsigned int db) {
    return raceDetails(db)->base.conditions[26];
}

ee_u64 raceRecordCondByte433(unsigned int db) {
    return raceDetails(db)->base.conditions[25];
}

ee_u64 raceRecordCondByte432(unsigned int db) {
    return raceDetails(db)->base.conditions[24];
}

ee_u64 raceRecordCondByte431(unsigned int db) {
    return raceDetails(db)->base.conditions[23];
}

ee_u64 raceRecordCondByte430(unsigned int db) {
    return raceDetails(db)->base.conditions[22];
}

ee_u64 raceRecordCondByte429(unsigned int db) {
    return raceDetails(db)->base.conditions[21];
}

ee_u64 raceRecordCondByte428(unsigned int db) {
    return raceDetails(db)->base.conditions[20];
}

ee_u64 raceRecordCondByte419(unsigned int db) {
    return raceDetails(db)->base.conditions[11];
}

ee_u64 raceRecordCondByte418(unsigned int db) {
    return raceDetails(db)->base.conditions[10];
}

ee_u64 raceRecordCondByte417(unsigned int db) {
    return raceDetails(db)->base.conditions[9];
}

ee_u64 raceRecordCondByte416(unsigned int db) {
    return raceDetails(db)->base.conditions[8];
}

ee_u64 raceRecordCondByte415(unsigned int db) {
    return raceDetails(db)->base.conditions[7];
}

ee_u64 raceRecordCondByte414(unsigned int db) {
    return raceDetails(db)->base.conditions[6];
}

ee_u64 raceRecordCondByte413(unsigned int db) {
    return raceDetails(db)->base.conditions[5];
}

ee_u64 raceRecordCondByte412(unsigned int db) {
    return raceDetails(db)->base.conditions[4];
}

ee_u64 raceRecordCondByte411(unsigned int db) {
    return raceDetails(db)->base.conditions[3];
}

ee_u64 raceRecordCondByte408(unsigned int db) {
    return raceDetails(db)->base.conditions[0];
}

ee_u64 raceRecordCondByte409(unsigned int db) {
    return raceDetails(db)->base.conditions[1];
}

ee_u64 raceRecordByte499(unsigned int db) {
    return raceDetails(db)->regulationMeta[1];
}

ee_u64 raceRecordByte498(unsigned int db) {
    return raceDetails(db)->regulationMeta[0];
}

ee_u64 raceRecordPrizeCarId(unsigned int db) {
    return raceDetails(db)->prizeCarId;
}

ee_u64 raceRecordByte485(unsigned int db) {
    return raceDetails(db)->rank;
}

ee_u64 raceRecordCondByte437(unsigned int db) {
    return raceDetails(db)->base.conditions[29];
}

int currentCategoryType(RaceDatabaseView *db) {
    return raceCategoryType(db, db->categoryId);
}

ee_u64 raceDatabaseHasBonus(unsigned int db) {
    return getRaceBonus(reinterpret_cast<RaceDatabaseView *>(db)) != 0;
}

extern "C" void *rtti_tf_RaceDataBase(void) {
    if (!__ti12RaceDataBase[0]) {
        rtti_tf_CarDataBase();
        __rtti_si(__ti12RaceDataBase, raceDatabaseTable.rttiRaceDataBase, rtti_ti_CarDataBase);
    }
    return __ti12RaceDataBase;
}
