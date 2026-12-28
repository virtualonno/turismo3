#include "core/garage/course_catalog.h"
#include "core/garage/event_times.h"
#include "gt3/edition.h"
#include "core/garage/garage_records.h"
#include "core/garage/grouped_records.h"
#include "core/garage/license_records.h"
#include "core/garage/record_data.h"
#include "core/garage/save_summary.h"
#include "core/garage/tuning_garage.h"
#include "core/menu/find_named.h"
#include "core/system/database_io.h"
#include "core/system/language_info.h"
#include "core/system/pdistd_heap.h"
#include <string.h>

// The tables of the product file by the kind its directory gives them.
enum ProductTable {
    PRODUCT_DEMO_SETTINGS = 0,
    PRODUCT_COURSES = 4,
    PRODUCT_COURSE_BESTS = 6,
    PRODUCT_ARCADE_COURSES = 8,
    PRODUCT_PRICES = 10,
    PRODUCT_DEMOS = 12,
    PRODUCT_DEMO_REPLAYS = 13,
    PRODUCT_ARCADE_CARS = 14,
    PRODUCT_EVENTS = 15
};

struct CatalogSection {
    unsigned kind;
    void *table;
};

struct CatalogDirectory {
    int count;
    CatalogSection *sections;
};

extern "C" {
CatalogDirectory *fixupDirectory(void *file) __asm__("fixup__15StringPairTable");
DemoSettings *fixupDemoSettings(void *table) __asm__("carModelPlayerPtr");
}

// Reads the product file and relocates each table it declares. The demo replays are the one table
// that keeps whatever the allocation held when the file does not declare it.
CourseCatalog::CourseCatalog(const char *path)
    : file(0), directory(0), demoSettings(0), wide(0), compact(0), demos(0), courses(0), bests(0), groups(0), prices(0) {
    file = readDatabaseFile(path, 0, 0, 1, &databaseIoContext);
    directory = fixupDirectory(file);
    for (int i = 0; i < directory->count; ++i) {
        void *table = directory->sections[i].table;
        switch (directory->sections[i].kind) {
        case PRODUCT_DEMO_SETTINGS: demoSettings = fixupDemoSettings(table); break;
        case PRODUCT_ARCADE_CARS: wide = ((WideDirectory *)table)->fixup(); break;
        case PRODUCT_ARCADE_COURSES: compact = ((CompactDirectory *)table)->fixup(); break;
        case PRODUCT_DEMOS: demos = ((CatalogTable<DemoRow> *)table)->fixup(); break;
        case PRODUCT_COURSES: courses = ((CatalogTable<CourseRow> *)table)->fixup(); break;
        case PRODUCT_COURSE_BESTS: bests = ((CatalogTable<CourseBestRow> *)table)->fixup(); break;
        case PRODUCT_EVENTS: groups = ((CatalogTable<EventGroup> *)table)->fixup(); break;
        case PRODUCT_PRICES: prices = ((CatalogTable<PriceRow> *)table)->fixup(); break;
        case PRODUCT_DEMO_REPLAYS: demoReplays = ((CatalogTable<DemoReplayRow> *)table)->fixup(); break;
        }
    }
}

struct GarageDatabase {
    void *data;
    ~GarageDatabase();
};

GarageDatabase::~GarageDatabase() {
    pdistd::free(data);
}

int garageNamesMatch(const char *a, const char *b);

WideGroup *WideDirectory::find(int key) const {
    WideGroup *found = 0;
    int n = count;
    for (int i = 0; i < n; ++i) {
        if (garageNamesMatch((const char *)groups[i]->key, (const char *)key)) {
            found = groups[i];
            break;
        }
    }
    return found;
}

WideRecord *WideDirectory::entry(int index, int key) const {
    return find(key)->entries[index];
}

CompactGroup *CompactDirectory::find(int key) const {
    CompactGroup *found = 0;
    int n = count;
    for (int i = 0; i < n; ++i) {
        if (garageNamesMatch((const char *)groups[i]->key, (const char *)key)) {
            found = groups[i];
            break;
        }
    }
    return found;
}

CompactRecord *CompactDirectory::entry(int index, int key) const {
    return find(key)->entries[index];
}

int courseCatalogDemoIdleSeconds(unsigned int catalog) {
    return ((CourseCatalog *)catalog)->demoSettings->idleSeconds;
}

int courseCatalogDemoOption(unsigned int catalog) {
    return ((CourseCatalog *)catalog)->demoSettings->option;
}

int GroupedRecords::wideCount(int key) const {
    return wide->find(key)->count;
}

int GroupedRecords::wideKey(int index, int key) const {
    return wide->entry(index, key)->key;
}

int GroupedRecords::wideValue(int index, int key) const {
    return wide->entry(index, key)->value;
}

int GroupedRecords::wideField10(int index, int key) const {
    return wide->entry(index, key)->groupLevel;
}

int GroupedRecords::wideField12(int index, int key) const {
    return wide->entry(index, key)->detailValue;
}

int highestWideField(const GroupedRecords *records, int key) {
    int best = 0;
    int n = records->wideCount(key);
    for (int i = 0; i < n; ++i) {
        int value = records->wideField10(i, key);
        if (best < value) best = value;
    }
    return best;
}

int GroupedRecords::wideEnabled(int index, int key) const {
    return wide->entry(index, key)->enabled == 1;
}

struct WideNameRecord {
    const char *name;
    int value;
};

struct WideNameGroup {
    int id, count;
    WideNameRecord **values;
};

struct WideNameDirectory {
    int count;
    WideNameGroup **groups;
};

struct WideNameTable {
    unsigned char reserved[12];
    WideNameDirectory *groups;

    int find(const char *name);
};

int WideNameTable::find(const char *name) {
    for (int i = 0; i < groups->count; ++i) {
        WideNameGroup *group = groups->groups[i];
        for (int j = 0; j < group->count; ++j) {
            WideNameRecord *entry = group->values[j];
            if (!strcmp(entry->name, name)) return entry->value;
        }
    }
    return 0;
}

int GroupedRecords::compactCount(int key) const {
    return compact->find(key)->count;
}

int GroupedRecords::compactKey(int index, int key) const {
    return compact->entry(index, key)->key;
}

int GroupedRecords::compactField5(int index, int key) const {
    return compact->entry(index, key)->subCategory;
}

int GroupedRecords::compactField6(int index, int key) const {
    return compact->entry(index, key)->groupIndex;
}

int highestCompactField(const GroupedRecords *records, int key) {
    int best = 0;
    int n = records->compactCount(key);
    for (int i = 0; i < n; ++i) {
        int value = records->compactField6(i, key);
        if (best < value) best = value;
    }
    return best;
}

int GroupedRecords::compactField8(int index, int key) const {
    return compact->entry(index, key)->entryValue;
}

int GroupedRecords::compactEnabled(int index, int key) const {
    return compact->entry(index, key)->enabled == 1;
}

int findCompactRecord(const GroupedRecords *records, const char *name, int key) {
    CompactGroup *group = records->compact->find(key);
    for (int i = 0; i < group->count; ++i) {
        if (strcmp((const char *)group->entries[i]->key, name) == 0) return i;
    }
    return -1;
}

int courseCatalogDemoCount(unsigned int catalog) {
    return ((CourseCatalog *)catalog)->demos->count;
}

const char *courseCatalogDemoEvent(unsigned int catalog, unsigned int index) {
    return ((CourseCatalog *)catalog)->demos->rows[index]->event;
}

const char *courseCatalogDemoCourse(unsigned int catalog, unsigned int index) {
    return ((CourseCatalog *)catalog)->demos->rows[index]->course;
}

const char *courseCatalogDemoCar(unsigned int catalog, unsigned int index) {
    return ((CourseCatalog *)catalog)->demos->rows[index]->car;
}

int courseCatalogDemoPosition(unsigned int catalog, unsigned int index) {
    return ((CourseCatalog *)catalog)->demos->rows[index]->position;
}

int courseCatalogDemoRequired(unsigned int catalog, unsigned int index) {
    return ((CourseCatalog *)catalog)->demos->rows[index]->required;
}

CourseRow **CourseCatalog::course(const char *key) const {
    return gt2k_menu::findNamed(courses->rows, courses->count, key);
}

int CourseCatalog::contains(const char *key) const {
    return gt2k_menu::findNamed(courses->rows, courses->count, key) != 0;
}

int courseCatalogCourseCount(unsigned int catalog) {
    return ((CourseCatalog *)catalog)->courses->count;
}

unsigned CourseCatalog::courseIndex(const char *key) const {
    CourseRow **base = courses->rows;
    return ((unsigned)course(key) - (unsigned)base) / sizeof(*base);
}

int CourseCatalog::courseValue(const char *key) const {
    return (*course(key))->value;
}

const char *courseCatalogCourseName(unsigned int catalog, unsigned int index) {
    return ((CourseCatalog *)catalog)->courses->rows[index]->name;
}

CourseBestRow **CourseCatalog::best(const char *key) const {
    return gt2k_menu::findNamed(bests->rows, bests->count, key);
}

int courseCatalogBestCount(unsigned int catalog) {
    return ((CourseCatalog *)catalog)->bests->count;
}

unsigned CourseCatalog::bestIndex(const char *key) const {
    CourseBestRow **base = bests->rows;
    return ((unsigned)best(key) - (unsigned)base) / sizeof(*base);
}

CourseDatabase *currentCourseDatabase = 0;

#if GT3_LOCALIZED_TEXT
extern "C" int strcmp(const char *a, const char *b);
// Cars sold under another name, with one bit per language that uses it.
struct RegionalCarName {
    const char *code, *regional;
    int languages;

    RegionalCarName(const char *from, const char *to, int mask)
        : code(from), regional(to), languages(mask) {}

    const char *match(const char *name, int language) const {
        if ((languages >> language & 1) && strcmp(code, name) == 0)
            return regional;
        return 0;
    }
};

const char *regionalCarCode(const char *code, int *replaced) {
    if (replaced)
        *replaced = 0;
    if (!code)
        return 0;
    static RegionalCarName names[8] = {
        RegionalCarName("opel_astra_race_00", "vauxhall_astra_race_00", 4),
        RegionalCarName("opel_speedster_00", "vauxhall_vx220_00", 4),
        RegionalCarName("opel_calibra_race_95", "vauxhall_calibra_race_95", 4),
        RegionalCarName("viper_gtsr_oreca_00", "dodge_viper_gtsr_oreca_00", 2),
        RegionalCarName("s2000_99", "s2000_a_99", 2),
        RegionalCarName("s2000_99_ext", "s2000_a_99_ext", 2),
        RegionalCarName("s2000_99", "s2000_e_99", 124),
        RegionalCarName("s2000_99_ext", "s2000_e_99_ext", 124),
    };
    for (unsigned i = 0; i < 8; ++i) {
        const char *regional = names[i].match(code, languageInfo.lang);
        if (regional) {
            if (replaced)
                *replaced = 1;
            return regional;
        }
    }
    return code;
}
#endif

int countSingleEventGroups(const CourseCatalog *catalog) {
    CatalogTable<EventGroup> *groups = catalog->groups;
    int count = 0;
    int i = 0;
    if (i < groups->count) {
        volatile CatalogTable<EventGroup> *table = groups;
        do {
            if (table->rows[i]->count == 1) ++count;
        } while (++i < table->count);
    }
    return count;
}

int courseCatalogGroupCount(unsigned int catalog) {
    return ((CourseCatalog *)catalog)->groups->count;
}

const char *courseCatalogGroupName(unsigned int catalog, unsigned int index) {
    return ((CourseCatalog *)catalog)->groups->rows[index]->name;
}

EventGroup *CourseCatalog::group(const char *key) const {
    return *gt2k_menu::findNamed(groups->rows, groups->count, key);
}

int CourseCatalog::eventCount(const char *key) const {
    return group(key)->count;
}

#if !GT3_LOCALIZED_TEXT
const char *eventCarCode(const CourseCatalog *catalog, const char *key, int index) {
    EventGroup *group = catalog->group(key);
    if (index >= 0 && index < group->count)
        return group->events[index]->carCode;
    return 0;
}
#else
const char *eventCarCode(const CourseCatalog *catalog, const char *key, int index, int *changed) {
    EventGroup *group = catalog->group(key);
    if (changed) *changed = 0;
    if (index >= 0 && index < group->count) {
        const char *code = group->events[index]->carCode;
        return regionalCarCode(code, changed);
    }
    return 0;
}
#endif

unsigned eventGroupField(const CourseCatalog *catalog, const char *key, int index) {
    EventGroup *group = catalog->group(key);
    if (index >= 0 && index < group->count)
        return group->events[index]->color;
    return -1;
}

unsigned CourseCatalog::groupIndex(const char *key) const {
    EventGroup **base = groups->rows;
    EventGroup **row = gt2k_menu::findNamed(base, groups->count, key);
    return ((unsigned)row - (unsigned)base) / sizeof(*base);
}

int CourseCatalog::eventValue(const char *key, int index) const {
    return group(key)->events[index]->odds;
}

PriceRow *CourseCatalog::price(const char *key) const {
    return *gt2k_menu::findNamed(prices->rows, prices->count, key);
}

int lookupServicePrice(CourseDatabase *db, const char *name) {
    int price = reinterpret_cast<CourseCatalog *>(db)->price(name)->price;
    if (!languageInfo.lang)
        price *= 100;
    return price;
}

int courseCatalogDemoReplayCount(unsigned int catalog) {
    return ((CourseCatalog *)catalog)->demoReplays->count;
}

const char *courseCatalogDemoReplayName(unsigned int catalog, unsigned int index) {
    return ((CourseCatalog *)catalog)->demoReplays->rows[index]->name;
}

int courseCatalogDemoReplayRequired(unsigned int catalog, unsigned int index) {
    return ((CourseCatalog *)catalog)->demoReplays->rows[index]->required;
}

void initializeCourseDatabase() {
    if (!currentCourseDatabase) {
        // The European disc selects its product configuration by language.
#if GT3_MULTI_LANGUAGE_BOOT
        char path[128];
        switch (languageInfo.lang) {
        case 0:
            __builtin_memcpy(path, "gameconf/product.gcf", sizeof("gameconf/product.gcf"));
            break;
        case 1:
            __builtin_memcpy(path, "gameconf/product_us.gcf", sizeof("gameconf/product_us.gcf"));
            break;
        default:
            __builtin_memcpy(path, "gameconf/product_eu.gcf", sizeof("gameconf/product_eu.gcf"));
            break;
        }
#else
        const char *path = "gameconf/product.gcf";
#endif
        currentCourseDatabase = (CourseDatabase *)new CourseCatalog(path);
    }
}

CourseDatabase *getCourseDatabase() {
    return currentCourseDatabase;
}
