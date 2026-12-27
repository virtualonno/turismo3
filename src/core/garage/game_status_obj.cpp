#include <new>
#include "core/garage/game_status_layout.h"
#include "core/hud/race_message_clear.h"
#include "core/garage/game_status_fold_layout.h"
#include "core/garage/grouped_records.h"
#include "core/garage/save_summary.h"
#include "core/garage/tuning_garage.h"
#include "core/race/saved_garage.h"
#include "core/garage/event_times.h"
#include "core/garage/garage_records.h"
#include "core/garage/license_records.h"
#include "core/garage/status_slots.h"
#include "core/garage/garage_car_base_info.h"
#include "core/garage/garage_car_cell.h"
#include "core/garage/car_information_flags.h"
#include "core/garage/named_value.h"
#include "core/garage/garage_random.h"
#include "core/garage/time_attack_record.h"
#include "core/garage/machine_test_record.h"
#include "core/menu/object_layouts.h"
#include "core/menu/plist.h"
#define GT3_EMIT_OPERATOR_DIRECT
#include "core/menu/operator_base.h"
#include "core/race/race_entry.h"
#include "core/system/class_info_storage.h"
#include "core/system/serialize.h"
#include "core/system/virtual_slot.h"
#include "gt3/edition.h"
#include "gt3/compiler.h"
#include <string.h>

typedef GroupedRecords CourseDatabase;

extern "C" {
CourseDatabase *getCourseDatabase();
unsigned long carDatabaseKey(const char *name);
void __rtti_si(void *, const char *, void *);
void __rtti_class(void *, const char *, const GarageCarBaseInfo *, int);
void *__tf14CarInformation();
void destroyCellValue(void *, int) __asm__("_$_14CarInformation");
void destroyList(void *list, int flags) __asm__("_$_Q29gt2k_menu5pList");
void clearEntries__FPUc(void *entries);
void resetEntryList__FUi(void *entries);
void gameStatusPlayerPtr(void *entries);
void constructCarEquipments(void *entry);
void destroyCarEquipments(void *entry, int flags);
void clear__Q29gt2k_menu5pList(void *list);
void *memcpy(void *dst, const void *src, unsigned int n);
int packedSize__C11CourseRanks();
const void *loadRanks(void *, const void *, int) __asm__("readCourseRanks__FP10CourseRankUi");
const void *loadBests(void *, const void *, int) __asm__("readCourseBests__FPUiUi");
const void *loadEvents(void *, const void *, int) __asm__("readEventTimeSet__FPcUi");
const void *loadTrials(void *, const void *, int) __asm__("readCourseTimeSet__FPcUii");
const void *loadTimeAttack(void *, const void *, int) __asm__("load__19TimeAttackRecordSetPCv");
const void *loadMachineTest(void *, const void *, int) __asm__("load__20MachineTestRecordSetPCv");
const void *loadFlags(void *, const void *, int) __asm__("load__11CourseFlagsPCv");
const void *loadGrid(SavedGrid *, const void *, int) __asm__("readSavedGrid__FP9SavedGridPCUc");
unsigned char *writeSaveHeader(const SavedGarage *, void *) __asm__("writeHeader__Q29Serialize4BasePv");
void *writeRanks(const void *, void *) __asm__("write__C11CourseRanksUi");
void *writeBests(const void *, void *) __asm__("writeCourseBests__FPCUiUi");
void *writeEvents(const void *, void *) __asm__("writeEventRecords__FPC16EventRecordBlockUi");
void *writeTrials(const void *, void *) __asm__("writeTrialRecords__FPC16TrialRecordBlockUi");
void *writeGrid(const void *, void *) __asm__("writeSavedGrid__FPC9SavedGridPUc");
void *__tfQ29gt2k_game10GameStatus(void);
void *__tfQ29gt2k_menut4List1Z11GarageWheel(void);
void *__tfQ29gt2k_menut4List1Z9GarageCar(void);
extern char garageCarCellVt[] __asm__("_vt$Q29gt2k_menut4Cell1Z9GarageCar");
extern char garageCarVt[] __asm__("_vt$9GarageCar");
extern char garageCarInfoVt[] __asm__("_vt$9GarageCar$14CarInformation");
extern char wheelListVtable[];
extern char wheelListBaseVtable[];
extern char carListVtable[];
extern char carListBaseVtable[];
extern int cellBaseType[2] __asm__("__tiQ29gt2k_menu5pCell");
extern int garageCarCellType[] __asm__("__tiQ29gt2k_menut4Cell1Z9GarageCar");
extern int garageCarTypeInfo[4] __asm__("__ti9GarageCar");
extern int __ti14CarInformation[];
extern int __tiQ29gt2k_menu5pList[2];
extern int __tiQ29Serialize4Base[2];
extern const char inventoryCarName[];
extern const GarageCarBaseInfo inventoryCarBases[2];
extern const char inventoryCellName[];
}

extern int languageInfo;
extern Serialize::ClassInfo gameStatusClassInfo;
extern const char gameStatusClassName[];
extern const Serialize::ClassOps gameStatusOps;

int lookupServicePrice(CourseDatabase *, const char *) __asm__("lookupServicePrice__FP14CourseDatabasePCc");
void setWheelEntry(WheelEntry *entry, const char *name);
void resetWheelEntry(WheelEntry *);
const char *wheelEntryName(const WheelEntry *);
int garageNamesMatch(const char *, const char *);
void resetCarEntry(GarageCarEntry *);
GarageCarEntry *copyCarEntry(GarageCarEntry *, const GarageCarEntry *);
void populateCarEntry(GarageCarEntry *, const char *);
const unsigned char *readCarEntry(GarageCarEntry *, const unsigned char *);
const unsigned char *readWheelEntry(WheelEntry *, const unsigned char *);
unsigned char *writeCarEntry(const GarageCarEntry *, unsigned char *);
unsigned char *writeWheelEntry(const WheelEntry *, unsigned char *);
WheelEntry *addGarageWheel(TuningGarage *, const char *);
int getCarPrice(void *);
struct LicenseGroup;
int countTrialWins(TrialRecordSet *);
int trialRecordCount();
int countLicensePasses(LicenseGroup *);
int licenseTotalTestCount();
int eventTimeSetTotalCount();
int highestCompactField(const GroupedRecords *, int);
int serializedCarEntrySize();
int serializedWheelEntrySize();
int licenseRecordBytes();
int courseBestBytes();
int eventRecordBytes();
int trialRecordBytes();
int courseFlagsPackedSize();
int entryListPackedSize();

gt2k_menu::pCell *savedGarageSelectedCar(unsigned int garage);
void updateRiddenCar(TuningGarage *garage, GarageCarEntry *car) __asm__("updateRiddenCar__FP12TuningGarageUx");
gt2k_menu::pCell *savedGarageCarAt(unsigned int garage, int index);
int savedGarageCarCount(unsigned int garage);
float getGarageCompletionRatio(TuningGarage *garage);
int garagePackedSize(int cars, int wheels);

struct GarageCarInventoryEntry {
    void *links[4];
    unsigned char info[536];
    int present, index;
};

struct GarageCarInventoryLayout {
    char prefix[24];
    long long money;
    int reserved[3];
    int nextId, selected, focused, count;
    char pad[196 - 60];
    int awards;
    char pad2[312 - 200];
    GarageCarInventoryEntry cars[200];
    gt2k_menu::pList list;
};

struct GarageCarSpec : EntryCarSpec {
    GarageCarSpec() { constructCarEquipments(this); }
    ~GarageCarSpec() { destroyCarEquipments(this, 2); }
};

Serialize::ClassInfo *getGameStatusClassInfo() {
    return &gameStatusClassInfo;
}

// registerGameStatus constructs it.
ClassInfoStorage gameStatusClassInfoStorage __asm__("gameStatusClassInfo");

extern "C" {
Serialize::Base *slot_activeStatus() __asm__("activeStatus__9gt2k_gamev");
void slot_keepStatus(Serialize::Base *) __asm__("coreEmptyHookFive");
}

namespace gt2k_game {

GameStatusRecordsView *currentGameStatus = 0;

} // namespace gt2k_game

// Hands out its one live object, so releasing it does nothing.
extern const Serialize::ClassOps gameStatusOps = { slot_activeStatus, slot_keepStatus };

namespace gt2k_game {

void ensureGameStatus() {
    if (!currentGameStatus) {
        currentGameStatus = (GameStatusRecordsView *)new GameStatusAllocation();
        GarageRecordBlock::restoreSelection();
    }
}

GameStatusRecordsView *getGameStatus() {
    return currentGameStatus;
}

GameStatusObj::GameStatusObj() {
    init();
}

GameStatusObj::~GameStatusObj() {
    carList.clear();
    wheelList.clear();
}

void GameStatusObj::init() {
    days = 0;
    starts = 0;
    finishes = 0;
    initialized = 1;
    money = lookupServicePrice(getCourseDatabase(), "initial");
#if GT3_LOCALIZED_TEXT
    language = languageInfo;
#endif
    totalPrize = 0;
    wins = 0;
    fieldB8 = 0;
    fieldBC = 0;
    fieldC0 = 0;
    fieldC4 = 0;
    fieldC8 = 0;
    fieldCC = 0;
    podiums = 0;
    field38 = 0;
    field3c = 0;
#if GT3_LOCALIZED_TEXT
    languageFlag = 0;
#endif
    field40 = 0;
    field44 = 0;
    for (int i = 11; i >= 0; --i)
        slots[i] = 0;
    carList.clear();
    for (int i = 0; i < 200; ++i)
        resetCarEntry(reinterpret_cast<GarageCarEntry *>(&cars[i]));
    currentCar = -1;
    currentWheel = -1;
    wheelList.clear();
    for (int i = 0; i < 200; ++i)
        resetWheelEntry(reinterpret_cast<WheelEntry *>(&wheels[i]));
    addGarageWheel(reinterpret_cast<TuningGarage *>(this), 0);
    flag78 = 0;
#if !GT3_LOCALIZED_TEXT
    for (int i = 25; i >= 0; --i)
        flags[i] = 0;
#else
    for (int i = 23; i >= 0; --i)
        flags[i] = 0;
#endif
    licenses.clear();
    courseRanks.reset();
    courseBests.reset();
    eventTimes.reset();
    trialRecords.reset();
    timeAttacks.clearAll();
    machineTests.clearAll();
    clearEntries__FPUc(&entryFlags);
    resetEntryList__FUi(&recordEntries);
    session.reset();
}

} // namespace gt2k_game

void rideGarageCar(TuningGarage *garage, unsigned index) {
    garage->selectedCar = index;
    updateRiddenCar(garage, reinterpret_cast<GarageCarEntry *>(savedGarageSelectedCar((unsigned)garage)));
}

gt2k_menu::pCell *savedGarageSelectedCar(unsigned int garage) {
    int index = ((SavedGarage *)garage)->status.selectedCar;
    if (index < 0) {
        return 0;
    }
    return savedGarageCarAt(garage, index);
}

extern "C" void rideGarageCar__FP12TuningGarageUi(TuningGarage *, int);
void clearRiddenCar(TuningGarage *garage) {
    rideGarageCar__FP12TuningGarageUi(garage, -1);
}

GarageCarEntry *availableCarEntry(TuningGarage *garage) {
    SavedGarage *saved = (SavedGarage *)garage;
    GarageCarEntry *entry = 0;
    for (int i = 0; i < 200; ++i) {
        if (!saved->carPool[i].inUse()) {
            entry = &saved->carPool[i];
            break;
        }
    }
    return entry;
}

void insertGarageEntry(TuningGarage *garage, GarageCarEntry *entry) {
    GarageCarInventoryLayout *state = (GarageCarInventoryLayout *)garage;
    entry->state.index = state->nextId;
    ++state->nextId;
    state->list.pushFront((gt2k_menu::pCell *)entry);
    ++state->count;
    if (state->selected >= 0) ++state->selected;
}

GarageCarRecord *addGarageCar(TuningGarage *garage, unsigned key, int color) {
    GarageCarEntry *entry = availableCarEntry(garage);
    if (!entry) return 0;
    const char *name = (const char *)key;
    {
        GarageCarSpec spec;
        if (!spec.setCarId(carDatabaseKey(name))) return 0;
    }
    populateCarEntry(entry, name);
    ((EntryCarSpec *)entry->info)->setColorIndex(color);
    insertGarageEntry(garage, entry);
    return (GarageCarRecord *)entry;
}

GarageCarRecord *addGuestCar(TuningGarage *garage, void *source) {
    GarageCarEntry *entry = availableCarEntry(garage);
    if (!entry) return 0;
    copyCarEntry(entry, (GarageCarEntry *)source);
    reinterpret_cast<EntryCarSpec *>(entry->info)->keys[26] = 0;
    insertGarageEntry(garage, entry);
    return (GarageCarRecord *)entry;
}

void removeGarageEntry(TuningGarage *garageArg, GarageCarEntry *entry) {
    GarageCarInventoryLayout *garage = (GarageCarInventoryLayout *)garageArg;
    if (!entry) return;
    int index = garage->list.indexOf((gt2k_menu::pCell *)entry);
    if (index == garage->selected) garage->selected = -1;
    else if (index < garage->selected) --garage->selected;
    garage->focused = garage->selected;
    garage->list.remove((gt2k_menu::pCell *)entry);
    --garage->count;
    for (int i = 0; i < 200; ++i) {
        if ((GarageCarEntry *)&garage->cars[i] == entry) {
            resetCarEntry(entry);
            break;
        }
    }
}

void buyGarageCarColor(void *status, unsigned carKey, int color) {
    TuningGarage *garage = static_cast<TuningGarage *>(status);
    GarageCarRecord *car = addGarageCar(garage, carKey, color);
    if (car) {
        garage->money -= getCarPrice(car->info);
        car->engine.overhaul();
    }
}

void buyGuestGarageCar(TuningGarage *garage, void *spec) {
    GarageCarRecord *car = addGuestCar(garage, spec);
    if (car)
        garage->money -= getCarPrice(car->info);
}

void awardGarageCar(TuningGarage *garage, const char *name, unsigned color) {
    GarageCarInventoryLayout *state = (GarageCarInventoryLayout *)garage;
    GarageCarEntry *entry = availableCarEntry(garage);
    if (entry) {
        populateCarEntry(entry, name);
        ((EntryCarSpec *)entry->info)->setColorId(color);
        ++state->awards;
        insertGarageEntry(garage, entry);
    }
}

void sellGarageCar(TuningGarage *garage, unsigned index) {
    GarageCarInventoryLayout *state = (GarageCarInventoryLayout *)garage;
    GarageCarEntry *entry = (GarageCarEntry *)state->list.at(index);
    state->money += getCarPrice(entry->info) / 4;
    removeGarageEntry(garage, entry);
}

int getGarageFinishRate(TuningGarage *garage) {
    SavedGarage *saved = (SavedGarage *)garage;
    int starts = saved->status.starts;
    if (starts) {
        return saved->status.finishes * 100 / starts;
    }
    return 0;
}

int getGarageAverageWinRate(TuningGarage *garage) {
    SavedGarage *saved = (SavedGarage *)garage;
    int starts = saved->status.starts;
    if (starts) {
        return saved->status.wins * 100 / starts;
    }
    return 0;
}

int savedGarageCarCount(unsigned int garage) {
    return ((SavedGarage *)garage)->status.carCount;
}

gt2k_menu::pList *savedGarageCarList(unsigned int garage) {
    return ((SavedGarage *)garage)->cars.cells();
}

gt2k_menu::pCell *savedGarageCarAt(unsigned int garage, int index) {
    return ((SavedGarage *)garage)->cars.cells()->at(index);
}

long getGarageTotalCarPrice(TuningGarage *garage) {
    long total = 0;
    SavedGarage *saved = (SavedGarage *)garage;
    InventoryCursor<GarageCarEntry> it(&saved->cars);
    while (GarageCarEntry *entry = it.next()) total = getCarPrice(entry->info) + total;
    return total;
}

int savedGarageWheelCount(unsigned int garage) {
    return ((SavedGarage *)garage)->wheels.cells()->size();
}

gt2k_menu::pList *savedGarageWheelList(unsigned int garage) {
    return ((SavedGarage *)garage)->wheels.cells();
}

gt2k_menu::pCell *savedGarageWheelAt(unsigned int garage, int index) {
    return ((SavedGarage *)garage)->wheels.cells()->at(index);
}

WheelEntry *addGarageWheel(TuningGarage *garage, const char *name) {
    GarageWithWheelPool *pool = reinterpret_cast<GarageWithWheelPool *>(garage);
    WheelEntry *wheel = pool->freeWheel();
    if (!wheel)
        return 0;
    setWheelEntry(wheel, name);
    pool->wheels.cells()->pushFront(reinterpret_cast<gt2k_menu::pCell *>(wheel));
    ++pool->status.wheelCount;
    return wheel;
}

void removeGarageWheel(TuningGarage *garageArg, WheelEntry *entry) {
    GarageWithWheelPool *garage = reinterpret_cast<GarageWithWheelPool *>(garageArg);
    if (!entry) return;
    garage->wheels.cells()->remove((gt2k_menu::pCell *)entry);
    ++garage->status.wheelCount;
    for (int i = 0; i < 200; ++i) {
        if (&garage->wheelPool[i] == entry) {
            resetWheelEntry(entry);
            break;
        }
    }
}

void buyGarageWheel(TuningGarage *garageArg, const char *code) {
    GarageWithWheelPool *garage = reinterpret_cast<GarageWithWheelPool *>(garageArg);
    if (addGarageWheel(garageArg, code))
        garage->status.money -= lookupServicePrice(getCourseDatabase(), "wheel");
}

void sellGarageWheel(TuningGarage *garageArg, int index) {
    GarageWithWheelPool *garage = reinterpret_cast<GarageWithWheelPool *>(garageArg);
    WheelEntry *entry = (WheelEntry *)garage->wheels.cells()->at(index);
    garage->status.money += lookupServicePrice(getCourseDatabase(), "wheel") / 4;
    removeGarageWheel(garageArg, entry);
}

int hasGarageWheel(void *status, const char *name) {
    TuningGarage *garage = (TuningGarage *)status;
    SavedGarage *saved = (SavedGarage *)garage;
    InventoryCursor<WheelEntry> it(&saved->wheels);
    while (WheelEntry *entry = it.next()) {
        const char *stored = wheelEntryName(entry);
        if (stored && garageNamesMatch(stored, name)) return 1;
    }
    return 0;
}

void StatusSlotOwner::copyFirst(const StatusSlot *slot) {
    records.copy(slot, 1);
    selected = -1;
}

void updateRiddenCar(TuningGarage *garage, GarageCarEntry *car) {
    GarageWithSession *state = reinterpret_cast<GarageWithSession *>(garage);
    state->session.attach(reinterpret_cast<StatusSlot *>(car), 1);
    if (car) {
        int index = 0;
        InventoryCursor<GarageCarEntry> it(&state->cars);
        while (GarageCarEntry *entry = it.next()) {
            if (entry == car)
                break;
            ++index;
        }
        state->status.riddenCar = index;
    } else {
        state->status.riddenCar = -1;
    }
}

void copyRiddenEntry(TuningGarage *garage, const GarageCarEntry *entry) {
    StatusSlots *slots = getGarageStatusSlots(garage);
    slots->copyEntry(entry, 1);
    ((GarageCarInventoryLayout *)garage)->focused = -1;
}

float getGarageCompletionRatio(TuningGarage *garage) {
    SavedGarage *save = reinterpret_cast<SavedGarage *>(garage);
    CourseRanks *courses = &save->courseRanks;
    int done = courses->countFirst();
    int total = courses->courseCount();

    EventTimeSet *events = &save->events;
    done += events->countTierCompletions();
    total += ((int (*)(EventTimeSet *))eventTimeSetTotalCount)(events);

    TrialRecordSet *trials = &save->trials;
    done += countTrialWins(trials);
    total += ((int (*)(TrialRecordSet *))trialRecordCount)(trials);

    LicenseGroup *licenses = (LicenseGroup *)&save->licenses;
    done += countLicensePasses(licenses);
    total += ((int (*)(LicenseGroup *))licenseTotalTestCount)(licenses);

    if (total == done)
        return 1.0f;
    float ratio = (float)done / (float)total;
    if (ratio > 0.99f)
        ratio = 0.99f;
    return ratio;
}

int isSingleRaceGroupCompleted(TuningGarage *garage, const char *mode, int group) {
    SavedGarage *save = reinterpret_cast<SavedGarage *>(garage);
    int i;
    const char *table = "SINGLE_RACE";
    int count = getCourseDatabase()->compactCount((int)table);
    for (i = 0; i < count; ++i) {
        if (getCourseDatabase()->compactField6(i, (int)table) == group) {
            const char *key = (const char *)getCourseDatabase()->compactKey(i, (int)table);
            if (save->events.bestRank(mode, carDatabaseKey(key)) != 0)
                break;
        }
    }
    return i >= count;
}

void updateSingleRaceAwards(TuningGarage *garage) {
    SavedGarage *save = reinterpret_cast<SavedGarage *>(garage);
    const char *table = "SINGLE_RACE";
    int count = getCourseDatabase()->compactCount((int)table);
    int groups = highestCompactField(getCourseDatabase(), (int)table) + 1;
    int group;
    for (group = save->status.arcadeCourseLevel; group < groups; ++group) {
        int i;
        for (i = 0; i < count; ++i) {
            if (getCourseDatabase()->compactField6(i, (int)table) == group) {
                const char *key = (const char *)getCourseDatabase()->compactKey(i, (int)table);
                EventTimeSet *events = &save->events;
                int easy = events->bestRank("AECT0001", carDatabaseKey(key));
                int normal = events->bestRank("ANCT0001", carDatabaseKey(key));
                int hard = events->bestRank("AHCT0001", carDatabaseKey(key));
                if (easy && normal && hard) break;
            }
        }
        if (i < count) break;
    }
    save->status.arcadeCourseLevel = group;
    int i;
    for (i = 0; i < 6; ++i) {
        if (isSingleRaceGroupCompleted(garage, "ANCT0001", i)) save->status.arcadeGroupsWon[i] = 1;
    }
    for (i = 0; i < 6; ++i) {
        if (isSingleRaceGroupCompleted(garage, "AHCT0001", i)) {
            save->status.arcadeGroupsWon[i] = save->status.arcadeGroupsWon[i + 6] = 1;
        }
    }
}

// The arcade cars come in groups: the first is open from the start, each other one once a group of
// courses is won.
int StatusChoices::available(int index) const {
    int group = index - 1;
    if (!index)
        return 1;
    return status.arcadeGroupsWon[group];
}

ee_u64 savedGarageHasSuperLicense(unsigned int garage) {
    ee_u64 val_1;

    val_1 = ((SavedGarage *)garage)->licenses.complete(4, 0);
    return val_1 != 0;
}

namespace gt2k_game {
GameStatusRecordsView *activeStatus() {
    return currentGameStatus;
}
}

extern "C" void coreEmptyHookFive(void) {
}

int garagePackedSize(int cars, int wheels) {
    int bytes = 304 + serializedCarEntrySize() * cars;
    bytes += serializedWheelEntrySize() * wheels;
    bytes += licenseRecordBytes();
    bytes += packedSize__C11CourseRanks();
    bytes += courseBestBytes();
    bytes += eventRecordBytes();
    bytes += trialRecordBytes();
    bytes += TimeAttackRecordSet::serializedSize();
    bytes += MachineTestRecordSet::serializedSize();
    bytes += courseFlagsPackedSize();
    bytes += entryListPackedSize();
    return bytes + GarageRecordBlock::packedSize();
}

int garageSaveBytes(GarageTotals *garage) {
    return garagePackedSize(garage->status.carCount, garage->status.wheelCount);
}

void garageMaxPackedSize(void) {
    garagePackedSize(200, 200);
    return;
}

void garageEmptyPackedSize(void) {
    garagePackedSize(0, 0);
    return;
}

#if GT3_GARAGE_RANDOM_STREAM
void saveGarageRandom(GarageRandomRecord *) __asm__("saveGarageRandom__FP18GarageRandomRecord");
void restoreGarageRandom(GarageRandomRecord *, const Serialize::Header *) __asm__("restoreGarageRandom__FP18GarageRandomRecordPCQ29Serialize6Header");

void saveGarageRandom(GarageRandomRecord *record) {
    record->seed = garageRandomSeed();
}

void restoreGarageRandom(GarageRandomRecord *record, const Serialize::Header *header) {
    bool oldFormat = false;
    unsigned seed = record->seed;
    if (header->majorVer < 7 || (header->majorVer == 7 && header->minorVer == 0))
        oldFormat = true;
    if (!oldFormat)
        setGarageRandomSeed(seed);
}
#endif

extern "C" void restoreGarageSeed(SavedGarage *, const Serialize::Header *) __asm__("restoreGarageRandom__FP18GarageRandomRecordPCQ29Serialize6Header");

ee_u64 savedGarageMajorVer(void) {
    return 7;
}

#if !GT3_SAVED_GAME_RESUME
int gt2k_game::GameStatusObj::getMinorVer() { return 0; }
#elif GT3_MULTI_LANGUAGE_BOOT
extern "C" unsigned int gameStatusMinorVersionEu(void) {
    return 2;
}
#else
ee_u64 savedGarageMinorVer(void) {
    return 1;
}
#endif

const void *loadGarage(SavedGarage *garage, const void *buffer, Serialize::Base *dest) {
    if (dest) return dest->unpackData(buffer, 0);
    Serialize::Header header;
    Serialize::Base *base = (Serialize::Base *)garage;
    const void *start = buffer;
    buffer = base->readHeader(&header, start);
    if (base->checkVersion(start, 0) == 2) return 0;
    memcpy(&garage->status, buffer, sizeof(garage->status));
    buffer = (const unsigned char *)buffer + sizeof(garage->status);
    garage->cars.cells()->clear();
    for (int i = 0; i < 200; ++i) resetCarEntry(&garage->carPool[i]);
    for (int i = 0; i < garage->status.carCount; ++i) {
        buffer = readCarEntry(&garage->carPool[i], (const unsigned char *)buffer);
        garage->cars.cells()->pushBack((gt2k_menu::pCell *)&garage->carPool[i]);
    }
    garage->wheels.cells()->clear();
    for (int i = 0; i < 200; ++i) resetWheelEntry(&garage->wheelPool[i]);
    for (int i = 0; i < garage->status.wheelCount; ++i) {
        buffer = readWheelEntry(&garage->wheelPool[i], (const unsigned char *)buffer);
        garage->wheels.cells()->pushBack((gt2k_menu::pCell *)&garage->wheelPool[i]);
    }
    buffer = garage->licenses.load(buffer, 0);
    buffer = loadRanks(&garage->courseRanks, buffer, 0);
    buffer = loadBests(&garage->courseBests, buffer, 0);
    buffer = loadEvents(&garage->events, buffer, 0);
    buffer = loadTrials(&garage->trials, buffer, 0);
    buffer = loadTimeAttack(&garage->timeAttack, buffer, 0);
    buffer = loadMachineTest(&garage->machineTest, buffer, 0);
    buffer = loadFlags(&garage->courseFlags, buffer, 0);
    EntryList *championship = &garage->championship;
    buffer = loadGrid((SavedGrid *)championship, buffer, 0);
    const void *end = garage->records.load(buffer);
    ((GarageSessionState *)garage->sessionStorage())->reset();
    updateRiddenCar((TuningGarage *)garage, reinterpret_cast<GarageCarEntry *>(savedGarageSelectedCar((unsigned)garage)));
    if (championship->active)
        updateRiddenCar((TuningGarage *)garage, reinterpret_cast<GarageCarEntry *>(savedGarageSelectedCar((unsigned)garage)));
#if GT3_GARAGE_RANDOM_STREAM
    restoreGarageSeed(garage, &header);
#endif
    return end;
}

static inline unsigned char *writeBytes(unsigned char *out, const void *source, int size) {
    memcpy(out, source, size);
    return out + size;
}

void *SavedGarage::save(void *buffer) {
    unsigned char *out = writeSaveHeader(this, buffer);
    stampSession();
    out = writeBytes(out, &status, sizeof(status));
    {
        InventoryCursor<GarageCarEntry> it(&cars);
        while (GarageCarEntry *car = it.next())
            out = writeCarEntry(car, out);
    }
    {
        InventoryCursor<WheelEntry> it(&wheels);
        while (WheelEntry *wheel = it.next())
            out = writeWheelEntry(wheel, out);
    }
    void *end = licenses.save(out);
    end = writeRanks(&courseRanks, end);
    end = writeBests(&courseBests, end);
    end = writeEvents(&events, end);
    end = writeTrials(&trials, end);
    end = timeAttack.save(end);
    end = machineTest.save(end);
    end = courseFlags.save(end);
    end = writeGrid(&championship, end);
    return records.write(end);
}

void getGarageSummary(TuningGarage *garage, GarageSummary *summary) {
    summary->kind = SAVE_KIND_GAME;
    summary->money = garage->money;
    summary->carCount = savedGarageCarCount((unsigned)garage);
    summary->license = garage->licenses.highestComplete();
    summary->days = garage->days;
    summary->completion = getGarageCompletionRatio(garage) * 100.0f;
}

inline void *operator new(unsigned int, Serialize::ClassInfo &storage) {
    return &storage;
}

void unregisterGameStatus() {
    gameStatusClassInfo.~ClassInfo();
}

void registerGameStatus() {
    new (gameStatusClassInfo) Serialize::ClassInfo(gameStatusClassName, &gameStatusOps);
}

extern "C" {
void slot_getClassInfo() __asm__("getGameStatusClassInfo__Fv");
void slot_destroy() __asm__("_$_Q29gt2k_game13GameStatusObj");
void slot_getDataSize() __asm__("garageSaveBytes__FP12GarageTotals");
void slot_getMajorVer() __asm__("savedGarageMajorVer__Fv");
void slot_checkVersion() __asm__("checkVersion__Q29Serialize4BasePCvPv");
void slot_unpackData() __asm__("loadGarage__FP11SavedGaragePCvPQ29Serialize4Base");
void slot_packData() __asm__("save__11SavedGaragePv");
void slot_getMeta() __asm__("getGarageSummary__FP12TuningGarageP13GarageSummary");
#if !GT3_SAVED_GAME_RESUME
void slot_getMinorVer() __asm__("getMinorVer__Q29gt2k_game13GameStatusObj");
#elif GT3_MULTI_LANGUAGE_BOOT
void slot_getMinorVer() __asm__("gameStatusMinorVersionEu");
#else
void slot_getMinorVer() __asm__("savedGarageMinorVer__Fv");
#endif
}

extern const char gameStatusClassName[] = "GameStatus";

// GameStatusObj's virtual table. Its members are defined across the garage units.
extern const VirtualSlot gameStatusTable[] __asm__("_vt$Q29gt2k_game13GameStatusObj");
const VirtualSlot gameStatusTable[] = {
    { 0, 0, (void (*)())__tfQ29gt2k_game10GameStatus },
    VIRTUAL_SLOT(getClassInfo),
    VIRTUAL_SLOT(destroy),
    VIRTUAL_SLOT(getDataSize),
    VIRTUAL_SLOT(getMajorVer),
    VIRTUAL_SLOT(getMinorVer),
    VIRTUAL_SLOT(checkVersion),
    VIRTUAL_SLOT(unpackData),
    VIRTUAL_SLOT(packData),
    VIRTUAL_SLOT(getMeta),
};

__asm__(
        ".section .rodata\n"
        ".balign 8\n"
        ".globl wheelListBaseVtable\n"
        "wheelListBaseVtable:\n"
        ".long 0x00000000\n"
        ".long garageWheelListTypeInfoFn__Fv\n"
        ".long 0x00000000\n"
        ".long destroyGarageWheelList__FPvi\n"
        ".long 0x00000000\n"
        ".long sort__Q29gt2k_menu5pListPFPCvPCv_i\n"
        ".balign 8\n"
        ".globl wheelListVtable\n"
        ".globl _vt$Q29gt2k_menut4List1Z11GarageWheel\n"
        "wheelListVtable:\n"
        "_vt$Q29gt2k_menut4List1Z11GarageWheel:\n"
        ".long 0x00000000\n"
        ".long __tfQ29gt2k_menut4List1Z11GarageWheel\n"
        ".long 0x00000000\n"
        ".long destroyWheelListBase__FPvi\n"
        ".long 0x00000000\n"
        ".long sort__Q29gt2k_menu5pListPFPCvPCv_i\n"
        ".balign 8\n"
        ".globl carListBaseVtable\n"
        "carListBaseVtable:\n"
        ".long 0x00000000\n"
        ".long garageCarListTypeInfoFn__Fv\n"
        ".long 0x00000000\n"
        ".long destroyGarageCarList__FPvi\n"
        ".long 0x00000000\n"
        ".long sort__Q29gt2k_menu5pListPFPCvPCv_i\n"
        ".balign 8\n"
        ".globl carListVtable\n"
        ".globl _vt$Q29gt2k_menut4List1Z9GarageCar\n"
        "carListVtable:\n"
        "_vt$Q29gt2k_menut4List1Z9GarageCar:\n"
        ".long 0x00000000\n"
        ".long __tfQ29gt2k_menut4List1Z9GarageCar\n"
        ".long 0x00000000\n"
        ".long destroyCarListBase__FPvi\n"
        ".long 0x00000000\n"
        ".long sort__Q29gt2k_menu5pListPFPCvPCv_i\n"
        ".long 0x0000fff0\n"
        ".long __tf9GarageCar\n"
        ".long 0x0000fe20\n"
        ".long _$_9GarageCar\n"
        ".long 0x00000000\n"
        ".long __tf9GarageCar\n"
        ".long 0x00000000\n"
        ".long _$_9GarageCar\n"
        ".long 0x00000000\n"
        ".long __lt__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell\n"
        ".long 0x00000000\n"
        ".long __ne__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell\n"
        ".long 0x00000000\n"
        ".long __tfQ29gt2k_menut4Cell1Z9GarageCar\n"
        ".long 0x00000000\n"
        ".long _$_Q29gt2k_menut4Cell1Z9GarageCar\n"
        ".long 0x00000000\n"
        ".long __lt__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell\n"
        ".long 0x00000000\n"
        ".long __ne__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell\n"
        ".long 0x65523331\n"
        ".long 0x746c7573\n"
        ".long 0x6d726554\n"
        ".long 0x00726142\n"
        ".long 0x65523431\n"
        ".long 0x746c7573\n"
        ".long 0x6c746954\n"
        ".long 0x72614265\n"
        ".long 0x00000000\n"
        ".long 0x00000000\n"
        ".long 0x65523531\n"
        ".long 0x79616c70\n"
        ".long 0x73756150\n"
        ".long 0x6e654d65\n"
        ".long 0x00000075\n"
        ".long 0x00000000\n"
        ".long 0x75615039\n"
        ".long 0x654d6573\n"
        ".long 0x0000756e\n"
        ".long 0x00000000\n"
        ".long 0x61523032\n"
        ".long 0x654d6563\n"
        ".long 0x6553756e\n"
        ".long 0x7463656c\n"
        ".long 0x646e6957\n"
        ".long 0x0000776f\n"
        ".long 0x61523431\n"
        ".long 0x654d6563\n"
        ".long 0x6957756e\n"
        ".long 0x776f646e\n"
        ".long 0x00000000\n"
        ".long 0x00000000\n"
        ".long 0x61523431\n"
        ".long 0x654d6563\n"
        ".long 0x7542756e\n"
        ".long 0x6e6f7474\n"
        ".long 0x00000000\n"
        ".long 0x00000000\n"
        ".long 0x67393251\n"
        ".long 0x5f6b3274\n"
        ".long 0x756e656d\n"
        ".long 0x704f3231\n"
        ".long 0x74617265\n"
        ".long 0x694c726f\n"
        ".long 0x00007473\n"
        ".long 0x00000000\n"
        ".long 0x67393251\n"
        ".long 0x5f6b3274\n"
        ".long 0x756e656d\n"
        ".long 0x694c3474\n"
        ".long 0x5a317473\n"
        ".long 0x67393251\n"
        ".long 0x5f6b3274\n"
        ".long 0x756e656d\n"
        ".long 0x704f3431\n"
        ".long 0x74617265\n"
        ".long 0x6f48726f\n"
        ".long 0x7265646c\n"
        ".long 0x00000000\n"
        ".long 0x00000000\n"
        ".long 0x67393251\n"
        ".long 0x5f6b3274\n"
        ".long 0x756e656d\n"
        ".long 0x704f3431\n"
        ".long 0x74617265\n"
        ".long 0x6f48726f\n"
        ".long 0x7265646c\n"
        ".long 0x00000000\n"
        ".long __tiQ29gt2k_menu8Operator\n"
        ".long 0x40000000\n"
        ".long __tiQ29gt2k_menut4Cell1ZQ29gt2k_menu14OperatorHolder\n"
        ".long 0x40000028\n"
        ".long 0x67393251\n"
        ".long 0x5f6b3274\n"
        ".long 0x756e656d\n"
        ".long 0x65433474\n"
        ".long 0x5a316c6c\n"
        ".long 0x67393251\n"
        ".long 0x5f6b3274\n"
        ".long 0x756e656d\n"
        ".long 0x704f3431\n"
        ".long 0x74617265\n"
        ".long 0x6f48726f\n"
        ".long 0x7265646c\n"
        ".long 0x00000000\n"
        ".long 0x00000000\n"
        ".long 0x61523131\n"
        ".long 0x694d6563\n"
        ".long 0x614d696e\n"
        ".long 0x00000070\n"
        ".long 0x61523132\n"
        ".long 0x6e4f6563\n"
        ".long 0x72616f62\n"
        ".long 0x65705364\n"
        ".long 0x656d6465\n"
        ".long 0x00726574\n"
        ".long 0x61523032\n"
        ".long 0x65526563\n"
        ".long 0x65746f6d\n"
        ".long 0x68636154\n"
        ".long 0x74656d6f\n"
        ".long 0x00007265\n"
        ".long 0x61523132\n"
        ".long 0x6e4f6563\n"
        ".long 0x72616f62\n"
        ".long 0x63615464\n"
        ".long 0x656d6f68\n"
        ".long 0x00726574\n"
        ".long 0x61523331\n"
        ".long 0x654d6563\n"
        ".long 0x42726574\n"
        ".long 0x00657361\n"
        ".long 0x61523032\n"
        ".long 0x61566563\n"
        ".long 0x4465756c\n"
        ".long 0x6c707369\n"
        ".long 0x61427961\n"
        ".long 0x00006573\n"
        ".long 0x61523531\n"
        ".long 0x69446563\n"
        ".long 0x616c7073\n"
        ".long 0x73614279\n"
        ".long 0x00000065\n"
        ".long 0x00000000\n"
        ".long 0x61523431\n"
        ".long 0x61436563\n"
        ".long 0x6172656d\n"
        ".long 0x65736142\n"
        ".long 0x00000000\n"
        ".long 0x00000000\n"
        ".long 0x6e553974\n"
        ".long 0x72417469\n"
        ".long 0x31616e65\n"
        ".long 0x34366955\n"
        ".long 0x00000000\n"
        ".long 0x00000000\n"
        ".previous\n");

void destroyWheelListBase(void *obj, int flags) __asm__("destroyWheelListBase__FPvi");
void destroyWheelListBase(void *obj, int flags) {
    ((GarageListHeader *)obj)->vtable = wheelListVtable;
    destroyList(obj, flags);
}

void destroyCarListBase(void *obj, int flags) __asm__("destroyCarListBase__FPvi");
void destroyCarListBase(void *obj, int flags) {
    ((GarageListHeader *)obj)->vtable = carListVtable;
    destroyList(obj, flags);
}

ee_u64 savedGarageStatusSlotsPtr(unsigned int param_0) {
    return (int)(param_0 + 0x307c8);
}

GarageRecordBlock *savedGarageRecordsPtr(unsigned int garage) {
    return &((SavedGarage *)garage)->records;
}

EntryList *savedGarageChampionshipPtr(unsigned int garage) {
    return &((SavedGarage *)garage)->championship;
}

CourseFlags *savedGarageCourseFlagsPtr(unsigned int garage) {
    return &((SavedGarage *)garage)->courseFlags;
}

MachineTestRecordSet *savedGarageMachineTestPtr(unsigned int garage) {
    return &((SavedGarage *)garage)->machineTest;
}

TimeAttackRecordSet *savedGarageTimeAttackPtr(unsigned int garage) {
    return &((SavedGarage *)garage)->timeAttack;
}

TrialRecordSet *savedGarageTrialsPtr(unsigned int garage) {
    return &((SavedGarage *)garage)->trials;
}

EventTimeSet *savedGarageEventsPtr(unsigned int garage) {
    return &((SavedGarage *)garage)->events;
}

CourseBests *savedGarageCourseBestsPtr(unsigned int garage) {
    return &((SavedGarage *)garage)->courseBests;
}

CourseRanks *savedGarageCourseRanksPtr(unsigned int garage) {
    return &((SavedGarage *)garage)->courseRanks;
}

LicenseRecords *savedGarageLicensesPtr(unsigned int garage) {
    return &((SavedGarage *)garage)->licenses;
}

#if GT3_SAVED_GAME_RESUME
ee_u64 savedGarageExtraWord208(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 208);
}
#endif

void StatusTotals::enableSecond(unsigned flags) {
    status.secondFlags |= flags;
}

ee_u64 savedGarageHasSecondFlags(unsigned int garage, ee_u64 flags) {
    return ((ee_u64)(int)((SavedGarage *)garage)->status.secondFlags & flags) != 0;
}

void StatusTotals::enableFirst(unsigned flags) {
    status.firstFlags |= flags;
}

ee_u64 savedGarageHasFirstFlags(unsigned int garage, ee_u64 flags) {
    return ((ee_u64)(int)((SavedGarage *)garage)->status.firstFlags & flags) != 0;
}

void setSavedGaragePlayedLongEnding(unsigned int garage, unsigned int played) {
    ((SavedGarage *)garage)->status.playedLongEnding = played;
}

void setSavedGaragePlayedShortEnding(unsigned int garage, unsigned int played) {
    ((SavedGarage *)garage)->status.playedShortEnding = played;
}

int getCoreWindowSlot48(void *garage) {
    return ((SavedGarage *)garage)->status.playedLongEnding;
}

int getCoreWindowSlot47(void *garage) {
    return ((SavedGarage *)garage)->status.playedShortEnding;
}

const char *savedGaragePlayerName(unsigned int garage) {
    return ((SavedGarage *)garage)->status.playerName;
}

void setSavedGaragePlayerName(unsigned int garage, const char *name) {
    strcpy(((SavedGarage *)garage)->status.playerName, name);
}

int StatusTotals::hasSelection() const {
    return status.riddenCar >= 0;
}

StatusSlot *StatusSlotOwner::firstSlot() const {
    return records.firstSlot();
}

int savedGarageArcadeCourseLevel(unsigned int garage) {
    return ((SavedGarage *)garage)->status.arcadeCourseLevel;
}

int getCoreWindowSlot49(void *garage) {
    return ((SavedGarage *)garage)->status.prizeCars;
}

int getCoreWindowSlot46(void *garage) {
    return ((SavedGarage *)garage)->status.trophies;
}

unsigned int savedGarageMileage(unsigned int garage) {
    return ((SavedGarage *)garage)->status.mileage;
}

long long savedGaragePrizeMoney(unsigned int garage) {
    return ((SavedGarage *)garage)->status.prizeMoney;
}

int savedGarageWins(unsigned int garage) {
    return ((SavedGarage *)garage)->status.wins;
}

int savedGarageStarts(unsigned int garage) {
    return ((SavedGarage *)garage)->status.starts;
}

long long savedGarageMoney(unsigned int garage) {
    return ((SavedGarage *)garage)->status.money;
}

int savedGarageDays(unsigned int garage) {
    return ((SavedGarage *)garage)->status.days;
}

unsigned int addSavedGarageTrophies(unsigned int garage, unsigned int count) {
    int *trophies = &((SavedGarage *)garage)->status.trophies;
    return *trophies += count;
}

unsigned int addSavedGarageMileage(unsigned int garage, unsigned int distance) {
    unsigned int *mileage = &((SavedGarage *)garage)->status.mileage;
    return *mileage += distance;
}

unsigned int incrementSavedGarageWins(unsigned int garage) {
    int *wins = &((SavedGarage *)garage)->status.wins;
    return ++*wins;
}

void StatusTotals::addSecond(int amount) {
    status.prizeMoney += amount;
}

unsigned int addSavedGarageFinishes(unsigned int garage, unsigned int count) {
    int *finishes = &((SavedGarage *)garage)->status.finishes;
    return *finishes += count;
}

unsigned int incrementSavedGarageStarts(unsigned int garage) {
    int *starts = &((SavedGarage *)garage)->status.starts;
    return ++*starts;
}

void StatusTotals::addFirst(int amount) {
    status.money += amount;
}

unsigned int addSavedGarageDays(unsigned int garage, unsigned int count) {
    int *days = &((SavedGarage *)garage)->status.days;
    return *days += count;
}

void copySavedGarageStatusSlotZero(unsigned int param_0, unsigned int param_1) {
    ((StatusSlots *)(param_0 + 0x307c8))->copyEntry((const GarageCarEntry *)param_1, 0);
}

void StatusSlotOwner::attachSecond(StatusSlot *slot) {
    records.attach(slot, 0);
}

void StatusSlotOwner::copySecond(const StatusSlot *slot) {
    records.copy(slot, 0);
}

void setSavedGarageMoney(unsigned int garage, ee_u64 money) {
    ((SavedGarage *)garage)->status.money = money;
}

void setCoreWordField8(unsigned int garage, unsigned int days) {
    ((SavedGarage *)garage)->status.days = days;
}

__asm__(".comm __tiQ29gt2k_game10GameStatus,12,8");
__asm__(".comm __ti15GarageWheelList,12,8");
__asm__(".comm __tiQ29gt2k_menut4List1Z11GarageWheel,12,8");
__asm__(".comm __ti13GarageCarList,12,8");
__asm__(".comm __tiQ29gt2k_menut4List1Z9GarageCar,12,8");

extern "C" {
extern int __tiQ29gt2k_game10GameStatus[3];
extern int __ti15GarageWheelList[3];
extern int __tiQ29gt2k_menut4List1Z11GarageWheel[3];
extern int __ti13GarageCarList[3];
extern int __tiQ29gt2k_menut4List1Z9GarageCar[3];

void *__tfQ29gt2k_game10GameStatus(void) {
    if (!__tiQ29gt2k_game10GameStatus[0]) {
        __tfQ29Serialize4Base();
        __rtti_si(__tiQ29gt2k_game10GameStatus, "Q29gt2k_game10GameStatus", __tiQ29Serialize4Base);
    }
    return __tiQ29gt2k_game10GameStatus;
}
}

void *garageWheelListTypeInfoFn(void) __asm__("garageWheelListTypeInfoFn__Fv");
void *garageWheelListTypeInfoFn(void) {
    if (!__ti15GarageWheelList[0]) {
        __tfQ29gt2k_menut4List1Z11GarageWheel();
        __rtti_si(__ti15GarageWheelList, "15GarageWheelList", __tiQ29gt2k_menut4List1Z11GarageWheel);
    }
    return __ti15GarageWheelList;
}

void destroyGarageWheelList(void *obj, int flags) __asm__("destroyGarageWheelList__FPvi");
void destroyGarageWheelList(void *obj, int flags) {
    ((GarageListHeader *)obj)->vtable = wheelListVtable;
    destroyList(obj, flags);
}

extern "C" void *__tfQ29gt2k_menut4List1Z11GarageWheel(void) {
    if (!__tiQ29gt2k_menut4List1Z11GarageWheel[0]) {
        __tfQ29gt2k_menu5pList();
        __rtti_si(__tiQ29gt2k_menut4List1Z11GarageWheel, "Q29gt2k_menut4List1Z11GarageWheel", __tiQ29gt2k_menu5pList);
    }
    return __tiQ29gt2k_menut4List1Z11GarageWheel;
}

__asm__(
        ".section .rodata\n"
        ".balign 8\n"
        ".long 0x61473131\n"
        ".long 0x65676172\n"
        ".long 0x65656857\n"
        ".long 0x0000006c\n"
        ".long 0x67393251\n"
        ".long 0x5f6b3274\n"
        ".long 0x756e656d\n"
        ".long 0x65433474\n"
        ".long 0x5a316c6c\n"
        ".long 0x61473131\n"
        ".long 0x65676172\n"
        ".long 0x65656857\n"
        ".long 0x0000006c\n"
        ".long 0x00000000\n"
        ".previous\n");

void *garageCarListTypeInfoFn(void) __asm__("garageCarListTypeInfoFn__Fv");
void *garageCarListTypeInfoFn(void) {
    if (!__ti13GarageCarList[0]) {
        __tfQ29gt2k_menut4List1Z9GarageCar();
        __rtti_si(__ti13GarageCarList, "13GarageCarList", __tiQ29gt2k_menut4List1Z9GarageCar);
    }
    return __ti13GarageCarList;
}

void destroyGarageCarList(void *obj, int flags) __asm__("destroyGarageCarList__FPvi");
void destroyGarageCarList(void *obj, int flags) {
    ((GarageListHeader *)obj)->vtable = carListVtable;
    destroyList(obj, flags);
}

extern "C" {
void *__tfQ29gt2k_menut4List1Z9GarageCar(void) {
    if (!__tiQ29gt2k_menut4List1Z9GarageCar[0]) {
        __tfQ29gt2k_menu5pList();
        __rtti_si(__tiQ29gt2k_menut4List1Z9GarageCar, "Q29gt2k_menut4List1Z9GarageCar", __tiQ29gt2k_menu5pList);
    }
    return __tiQ29gt2k_menut4List1Z9GarageCar;
}

inline void releaseGarageCell(char *cellObj, int flags) {
    carCellLayout(cellObj)->cell.dispatch = garageCarCellVt;
    destroyPCell(cellObj, flags);
}

inline void destroyGarageCar(char *cellObj, int flags) {
    carCellLayout(cellObj)->carDispatch = garageCarInfoVt;
    carCellLayout(cellObj)->cell.dispatch = garageCarVt;
    destroyCellValue(carCellLayout(cellObj)->car, 0);
    releaseGarageCell(cellObj, flags);
}

static inline void registerGarageCarBases() {
    __tf14CarInformation();
    rtti_tf_GarageCarCell();
}

void releaseInventoryCell(char *cellObj, int flags) {
    releaseGarageCell(cellObj, flags);
}

void *inventoryCarType() {
    if (!garageCarTypeInfo[0]) {
        registerGarageCarBases();
        __rtti_class(garageCarTypeInfo, inventoryCarName, inventoryCarBases, 2);
    }
    return garageCarTypeInfo;
}

void destroyInventoryCar(char *cellObj, int flags) {
    destroyGarageCar(cellObj, flags);
}

void *inventoryCarCellType() {
    if (!garageCarCellType[0]) {
        __tfQ29gt2k_menu5pCell();
        __rtti_si(garageCarCellType, inventoryCellName, cellBaseType);
    }
    return garageCarCellType;
}

extern const char inventoryCarName[] = "9GarageCar";
extern const GarageCarBaseInfo inventoryCarBases[2] = {
    { garageCarCellType, 0x40000000 }, { __ti14CarInformation, 0x40000010 }
};
extern const char inventoryCellName[] = "Q29gt2k_menut4Cell1Z9GarageCar";
}
