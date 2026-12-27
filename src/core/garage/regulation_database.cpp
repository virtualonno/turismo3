#include "core/garage/car_information.h"
#include "core/garage/car_information_flags.h"
#include "core/garage/equipment_records.h"
#include "core/garage/license_records.h"
#include "core/garage/parameter_database.h"
#include "core/garage/race_category.h"
#include "core/menu/game_status_owner.h"
#include "core/menu/records_menu_arg.h"
#include "core/race/show_room_car.h"
#include "core/system/virtual_slot.h"
#include "gt3/edition.h"
#include "gt3/edition_bindings.h"
#include <string.h>
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#include "core/garage/reguration_result_value.h"

RegurationResult checkRegulations(unsigned long key, void *parts);

struct EquipmentRecords;
struct EntryParts;
struct EntryCarSpec;
int equipmentVcdValue20(const EquipmentRecords *car);
int hasTurbine(EntryParts *car);
int failsStockRegulation(const EntryCarSpec *car);

struct RegulationRecord {
    unsigned char pad_0x000[400];
    unsigned long requiredCar;
    unsigned char pad_0x198[3];
    unsigned char license;
    unsigned char pad_0x19c[54];
    unsigned char type;
    unsigned char pad_0x1d3[33];
    unsigned char tuning, turbine, driveTrain;
};

struct AllowedCars {
    unsigned long id;
    unsigned long cars[32];
};

static inline const LicenseRecords *licenses() {
    return reinterpret_cast<const LicenseRecords *>(reinterpret_cast<char *>(gt2k_game::getGameStatus()) + 0x1f550);
}

enum RaceCategoryText {
    TEXT_CATEGORY_ARCADE,
    TEXT_CATEGORY_2P_BATTLE,
    TEXT_CATEGORY_LIMITED_TIME_TRIAL,
    TEXT_CATEGORY_FREE_TIME_TRIAL,
    TEXT_CATEGORY_GT_CHAMPIONSHIP,
    TEXT_CATEGORY_GT_LICENSE_B,
    TEXT_CATEGORY_GT_LICENSE_A,
    TEXT_CATEGORY_GT_LICENSE_IB,
    TEXT_CATEGORY_GT_LICENSE_IA,
    TEXT_CATEGORY_GT_LICENSE_SUPER,
    TEXT_CATEGORY_GT_LICENSE_RALLY,
    TEXT_CATEGORY_GT_MACHINE_TEST_400,
    TEXT_CATEGORY_GT_MACHINE_TEST_1000,
    TEXT_CATEGORY_GT_MACHINE_TEST_MAX,
    RACE_CATEGORY_TEXT_COUNT
};

extern const char *DatabaseRaceCategoryTranslations[RACE_CATEGORY_TEXT_COUNT];

int passesRegulations(const int *results) {
    for (int i = 0; i < 7; ++i) {
        if (i != 2 && results[i])
            return 0;
    }
    return 1;
}

int regulationRaceIndex(unsigned long id) {
    return carDatabaseIndex(&g_regulationDatabase, PART_TABLE_RACE, id);
}

int regulationCarIndex(unsigned long id) {
    return carDatabaseIndex(&g_regulationDatabase, PART_TABLE_CAR, id);
}

int regulationCategoryIndex(unsigned long id) {
    return carDatabaseIndex(&g_regulationDatabase, PART_TABLE_COURSE, id);
}

static inline ParameterTable *getTable(int type) {
    return static_cast<ParameterTable *>(carDatabaseTable(&g_regulationDatabase, type));
}

int regulationCategoryCount() {
    return getTable(PART_TABLE_COURSE)->count;
}

#if GT3_LOCALIZED_TEXT
int regulationCarCount() {
    return getTable(PART_TABLE_CAR)->count;
}
#endif

static inline const void *tableRow(ParameterTable *table, int index) {
    const char *row = table->records;
    row += table->stride * index;
    return row;
}

unsigned long regulationCategoryId(int index) {
    return *static_cast<const unsigned long *>(tableRow(getTable(PART_TABLE_COURSE), index));
}

unsigned long regulationCarId(int index) {
    return *static_cast<const unsigned long *>(tableRow(getTable(PART_TABLE_CAR), index));
}

static inline void *record(int type, unsigned long key) {
    return findCarDatabaseRecord(&g_regulationDatabase, type, key);
}

static inline CarCatalogRecord *catalogRecord(unsigned long key) {
    return static_cast<CarCatalogRecord *>(record(PART_TABLE_CAR, key));
}

extern int languageInfo;

const char *getMcTrackPrefix(unsigned long key) {
    const unsigned short *car = (const unsigned short *)catalogRecord(key);
    if (!car) return 0;
    int index;
    switch (languageInfo) {
    default:
    case 0:
        index = car[121];
        break;
#if GT3_LOCALIZED_TEXT
    case 2:
        index = car[128];
        break;
#else
    case 2:
#endif
    case 1: case 3: case 4: case 5: case 6:
        index = car[114];
        break;
    }
    return stringsTableEntryAt(g_regulationDatabase.descriptions, index);
}

const char *getMcTrackSuffix(unsigned long key) {
    const unsigned short *car = (const unsigned short *)catalogRecord(key);
    if (!car) return 0;
    int index;
    switch (languageInfo) {
    default:
    case 0:
        index = car[122];
        break;
#if GT3_LOCALIZED_TEXT
    case 2:
        index = car[129];
        break;
#else
    case 2:
#endif
    case 1: case 3: case 4: case 5: case 6:
        index = car[115];
        break;
    }
    return stringsTableEntryAt(g_regulationDatabase.descriptions, index);
}

// Prize and special cars carry the key of the base car that holds their name.
static inline unsigned long baseCarKey(unsigned long key) {
    void *variant = record(PART_TABLE_PRESET, key);
    if (!variant)
        variant = record(PART_TABLE_OPPONENT, key);
    if (variant)
        return static_cast<CarPresetRecord *>(variant)->carKey;
    return key;
}

const char *regulationBaseCarName(unsigned long key) {
    CarCatalogRecord *car = catalogRecord(baseCarKey(key));
    return stringsTableEntryAt(g_regulationDatabase.names, car->resourceName);
}

const char *regulationCategoryName(unsigned long key) {
    unsigned char *category = static_cast<unsigned char *>(record(PART_TABLE_COURSE, key));
    return stringsTableEntryAt(g_regulationDatabase.names, *reinterpret_cast<unsigned short *>(category + 10));
}

const char *regulationRaceName(unsigned long key) {
    unsigned char *race = static_cast<unsigned char *>(record(PART_TABLE_RACE, key));
    return stringsTableEntryAt(g_regulationDatabase.names, *reinterpret_cast<unsigned short *>(race + 496));
}

extern const VirtualSlot equipmentDatabaseDispatch[];
extern const int carEntryDispatch[];
extern const VirtualSlot equipmentDispatch[];

struct RegulationEquipmentData {
    unsigned long key;
    unsigned char settings[456];
};

struct RegulationEquipmentDatabase : ParameterFiles {
    const void *dispatch;

    RegulationEquipmentDatabase(const RegulationEquipmentDatabase &source) {
        dispatch = equipmentDatabaseDispatch;
        tables = source.tables;
        names = source.names;
        descriptions = source.descriptions;
    }
};

struct RegulationEquipment : RegulationEquipmentData, RegulationEquipmentDatabase {
    int selected;

    RegulationEquipment(const RegulationEquipment &source)
        : RegulationEquipmentData(source), RegulationEquipmentDatabase(source), selected(source.selected) {
        dispatch = equipmentDispatch;
    }
};

struct RegulationCar : RegulationEquipment {
    CarSaveInformation service;

    RegulationCar(const RegulationCar &source) : RegulationEquipment(source), service(source.service) {
        dispatch = carEntryDispatch;
    }
    ~RegulationCar();
};

// The garage cell and the stack copy share the car information destructor.
__asm__("_$_13RegulationCar = _$_14CarInformation");

struct RegulationGarageEntry {
    unsigned char links[16];
    RegulationCar car;
};

RegulationGarageEntry *savedGarageSelectedCar(unsigned status);

RegurationResult checkRegulations(unsigned long key) {
    RegulationGarageEntry *entry = savedGarageSelectedCar(reinterpret_cast<unsigned>(gt2k_game::getGameStatus()));
    RegulationCar car = entry->car;
    return checkRegulations(key, &car);
}

// The part tables a regulation can limit, in the order of its flags; 88 ends the list.
int regulationPartOrder[] = { 65, 56, 57, 58, 59, 60, 61, 62, 63, 64, 88 };

int regulationPartIndex(int part) {
    int i = 0;
    while (regulationPartOrder[i] != 88) {
        if (regulationPartOrder[i] == part)
            break;
        ++i;
    }
    return i;
}

RegurationResult checkRegulations(unsigned long key, void *parts) {
    RegurationResult result;
    const RegulationRecord *race =
        static_cast<RegulationRecord *>(findCarDatabaseRecord(&g_regulationDatabase, 32, key));
    ShowRoomCar car;
    car.setup(static_cast<CarEquipments *>(parts), 0);

    switch (race->license) {
    case 1: if (!licenses()->complete(0, 0)) result.flags[1] = 1; break;
    case 2: if (!licenses()->complete(1, 0)) result.flags[1] = 1; break;
    case 3: if (!licenses()->complete(2, 0)) result.flags[1] = 1; break;
    case 4: if (!licenses()->complete(3, 0)) result.flags[1] = 1; break;
    case 5: if (!licenses()->complete(4, 0)) result.flags[1] = 1; break;
    case 6: if (!licenses()->complete(5, 0)) result.flags[1] = 1; break;
    }

    const EquipmentRecords *equipment = static_cast<EquipmentRecords *>(parts);
    switch (race->driveTrain) {
    case 1: if (equipmentVcdValue20(equipment) != 1) result.flags[3] = 1; break;
    case 2: if (equipmentVcdValue20(equipment) != 0) result.flags[3] = 1; break;
    case 3: if (equipmentVcdValue20(equipment) != 2) result.flags[3] = 1; break;
    case 4: if (equipmentVcdValue20(equipment) != 3) result.flags[3] = 1; break;
    case 5: if (equipmentVcdValue20(equipment) != 4) result.flags[3] = 1; break;
    }

    if (race->requiredCar != carDatabaseKey("-")) {
        const unsigned long *allowed =
            static_cast<AllowedCars *>(findCarDatabaseRecord(&g_regulationDatabase, 33, race->requiredCar))->cars;
        int found = 0;
        for (int i = 0; i < 32; ++i) {
            if (*allowed == carDatabaseKey("-----")) break;
            if (*allowed++ == *static_cast<unsigned long *>(parts)) {
                found = 1;
                break;
            }
        }
        if (!found) result.flags[4] = 1;
    }

    switch (race->turbine) {
    case 1: if (hasTurbine(static_cast<EntryParts *>(parts))) result.flags[5] = 1; break;
    case 2: if (!hasTurbine(static_cast<EntryParts *>(parts))) result.flags[5] = 1; break;
    }

    const unsigned short *racing = reinterpret_cast<const unsigned short *>(static_cast<char *>(parts) + 16);
    switch (race->tuning) {
    case 2: if (!failsStockRegulation(static_cast<EntryCarSpec *>(parts))) result.flags[6] = 1; break;
    case 1: if (!*racing) result.flags[6] = 1; break;
    case 3:
        if (*racing) result.flags[6] = 1;
        if (failsStockRegulation(static_cast<EntryCarSpec *>(parts))) result.flags[6] = 1;
        break;
    }

    switch (race->type) {
    case 0: break;
    case 9: if (!static_cast<CarInformationFlags *>(parts)->test(66)) result.flags[0] = 1; break;
    }
    return result;
}

int isRaceTypeNine(const char *name) {
    return static_cast<unsigned char *>(record(PART_TABLE_RACE, carDatabaseKey(name)))[466] == 9;
}

#if !GT3_LOCALIZED_TEXT
// The later releases take the names of language 2 from these two columns. Japan has them as
// well, but only returns them here, so what it keeps in them is not known.
int regulationCarValue256(unsigned long id) {
    return catalogRecord(id)->languageModelName;
}

int regulationCarValue258(unsigned long id) {
    return catalogRecord(id)->languageSpecLabel;
}
#endif

int regulationCarValue248(unsigned long id) {
    return catalogRecord(id)->rawF8;
}

int regulationCarValue252(unsigned long id) {
    return catalogRecord(id)->rawFC;
}

void parseLicenseTest(const char *name, int *group, int *test);

void parseRaceCode(const char *name, RaceCategory *category, int *index) {
    *category = RACE_CATEGORY_NONE;
    *index = -1;
    switch ((char)(name[0] - 'A')) {
    case 'A' - 'A':
        switch (name[1]) {
        case 'T':
            if (name[2] == 'A') {
                *category = (RaceCategory)4;
            } else {
                *category = (RaceCategory)3;
                *index = (name[2] - '0') * 10;
                *index += name[3] - '1';
            }
            break;
        case '2': *category = (RaceCategory)2; break;
        default: *category = (RaceCategory)1; break;
        }
        break;
    case 'L' - 'A': parseLicenseTest(name, (int *)category, index); break;
    case 'E' - 'A': *category = (RaceCategory)7; break;
    case 'D' - 'A': *category = (RaceCategory)8; break;
    case 'M' - 'A':
        switch (name[1]) {
        case '1': *category = (RaceCategory)16; break;
        case '4': *category = (RaceCategory)15; break;
        case 'M': *category = (RaceCategory)17; break;
        }
        break;
    case 'G' - 'A': {
        int length = strlen(name);
        if (name[length - 3] != '0' || name[length - 4] != '0') {
            *category = (RaceCategory)6;
            *index = name[length - 1] - '0';
            *index = (name[length - 2] - '0') * 10 + *index - 1;
        } else {
            *category = (RaceCategory)5;
        }
        break;
    }
    }
}

void parseLicenseTest(const char *name, int *group, int *test) {
    *test = name[6] - '1';
    switch (name[2]) {
    case 'A':
        if (name[1] == 'I') *group = 12;
        else *group = 10;
        break;
    case 'B':
        if (name[1] == 'I') *group = 11;
        else *group = 9;
        break;
    case 'S': *group = 13; break;
    case 'R': *group = 14; break;
    }
}

/* The translated name of a category, or 0 for RACE_CATEGORY_NONE. */
const char *raceCategoryPrefix(int category) {
    const char *text = 0;
    switch (category) {
    case RACE_CATEGORY_ARCADE:
        text = DatabaseRaceCategoryTranslations[TEXT_CATEGORY_ARCADE];
        break;
    case RACE_CATEGORY_TWO_PLAYER:
        text = DatabaseRaceCategoryTranslations[TEXT_CATEGORY_2P_BATTLE];
        break;
    case RACE_CATEGORY_TIME_TRIAL:
        text = DatabaseRaceCategoryTranslations[TEXT_CATEGORY_LIMITED_TIME_TRIAL];
        break;
    case RACE_CATEGORY_FREE_RUN:
        text = DatabaseRaceCategoryTranslations[TEXT_CATEGORY_FREE_TIME_TRIAL];
        break;
    case RACE_CATEGORY_CHAMPIONSHIP:
    case RACE_CATEGORY_CHAMPIONSHIP_ROUND:
    case RACE_CATEGORY_CHAMPIONSHIP_E:
    case RACE_CATEGORY_CHAMPIONSHIP_D:
        text = DatabaseRaceCategoryTranslations[TEXT_CATEGORY_GT_CHAMPIONSHIP];
        break;
    case RACE_CATEGORY_LICENSE_B:
        text = DatabaseRaceCategoryTranslations[TEXT_CATEGORY_GT_LICENSE_B];
        break;
    case RACE_CATEGORY_LICENSE_A:
        text = DatabaseRaceCategoryTranslations[TEXT_CATEGORY_GT_LICENSE_A];
        break;
    case RACE_CATEGORY_LICENSE_IB:
        text = DatabaseRaceCategoryTranslations[TEXT_CATEGORY_GT_LICENSE_IB];
        break;
    case RACE_CATEGORY_LICENSE_IA:
        text = DatabaseRaceCategoryTranslations[TEXT_CATEGORY_GT_LICENSE_IA];
        break;
    case RACE_CATEGORY_LICENSE_S:
        text = DatabaseRaceCategoryTranslations[TEXT_CATEGORY_GT_LICENSE_SUPER];
        break;
    case RACE_CATEGORY_LICENSE_R:
        text = DatabaseRaceCategoryTranslations[TEXT_CATEGORY_GT_LICENSE_RALLY];
        break;
    case RACE_CATEGORY_TEST_400:
        text = DatabaseRaceCategoryTranslations[TEXT_CATEGORY_GT_MACHINE_TEST_400];
        break;
    case RACE_CATEGORY_TEST_1000:
        text = DatabaseRaceCategoryTranslations[TEXT_CATEGORY_GT_MACHINE_TEST_1000];
        break;
    case RACE_CATEGORY_TEST_MAX:
        text = DatabaseRaceCategoryTranslations[TEXT_CATEGORY_GT_MACHINE_TEST_MAX];
        break;
    }
    return text;
}

extern unsigned long usesHundredfoldCredits();
extern unsigned long usesUsLanguage();
extern "C" int usesPalRegionDatabase(void *);

typedef int (*RegionTest)(void *);

static inline int regionTwo() {
    return ((RegionTest)queryEntryLanguage)(&g_regulationDatabase);
}

static inline int regionOne() {
    return ((RegionTest)usesUsLanguage)(&g_regulationDatabase);
}

int hiddenByRegion(int restriction);

#if GT3_REGION_HIDDEN_CARS
namespace gt2k_menu {
int isCarHiddenByRegion(int key) {
    CarCatalogRecord *car = catalogRecord(baseCarKey(key));
    if (!car) return 1;
    return hiddenByRegion(car->hiddenRegions);
}
}

// Odd restrictions require a region; the following even code excludes it.
int hiddenByRegion(int restriction) {
    int hidden = 0;
    switch (restriction) {
    case 0: hidden = 0; break;
    case 1: hidden = !regionTwo(); break;
    case 2: hidden = regionTwo() != 0; break;
    case 3: hidden = !regionOne(); break;
    case 4: hidden = regionOne() != 0; break;
    case 5: hidden = !usesPalRegionDatabase(&g_regulationDatabase); break;
    case 6: hidden = usesPalRegionDatabase(&g_regulationDatabase) != 0; break;
    case 7: hidden = !((RegionTest)usesHundredfoldCredits)(&g_regulationDatabase); break;
    case 8: hidden = ((RegionTest)usesHundredfoldCredits)(&g_regulationDatabase) != 0; break;
    }
    return hidden;
}
#endif

// Lists every car's name in table order. The list is built once and kept.
int regulationCarNames(const char ***out) {
    static const char **names = 0;
    int count = getTable(PART_TABLE_CAR)->count;
    if (!names) {
        const char **next = new const char *[count];
        names = next;
        for (int i = 0; i < count; ++i) {
            const CarCatalogRecord *car =
                static_cast<const CarCatalogRecord *>(tableRow(getTable(PART_TABLE_CAR), i));
            *next++ = stringsTableEntryAt(g_regulationDatabase.names, car->resourceName);
        }
    }
    *out = names;
    return count;
}
