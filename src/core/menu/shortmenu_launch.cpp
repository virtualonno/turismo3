#include <new>
#include "core/menu/operator_base.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#include "core/menu/records_menu_arg_type.h"
#include "core/garage/reguration_result.h"
#include "core/system/unit_arena_64.h"
#include "core/race/race_camera_base.h"
#include "core/hud/race_display_types.h"
#include "core/menu/demo_path.h"
#include "core/hud/race_hud_types.h"
#include "core/menu/operator_list.h"
#include "core/race/race_menu_button.h"
#include "core/race/race_pause.h"
#include "core/race/replay_pause.h"
#include "core/race/result_bars.h"
#include "core/menu/smart_index_double_range.h"
#include "core/garage/course_ranks.h"
#include "core/garage/license_records.h"
#include "core/garage/race_category.h"
#include "core/garage/setting_archive.h"
#include "core/menu/control_base.h"
#include "core/menu/menu_race_db.h"
#include "core/menu/menu_se.h"
#include "core/menu/page_manager.h"
#include "core/menu/race_record_dialog.h"
#include "core/menu/race_records.h"
#include "core/garage/game_status_view.h"
#include "core/menu/render_base.h"
#include "core/menu/shortmenu_page.h"
#include "core/menu/shortmenu_state.h"
#include "core/race/driver_options.h"
#include "core/race/engine_condition.h"
#include "core/race/race_database.h"
#include "core/race/race_time_state.h"
#include "core/race/replay_header.h"
#include "core/race/series_results.h"
#include "core/race/show_room_car.h"
#include "core/records/machine_test_results.h"
#include "core/system/database_io.h"
#include "core/system/passcode.h"
#include "game/RaceSolitaire.h"
#include <string.h>
#include "core/system/rtti_runtime.h"

namespace gameAudio {

void stopPlayback();

} // namespace gameAudio

extern ShortMenuTextState *g_shortMenuTextState;
void setShortmenuRenderTarget(unsigned, unsigned);
void clearShortmenuRenderTarget(unsigned);
void releaseShortmenuHeap(unsigned);

struct RaceListNode {
    unsigned char linkHeader[0x10];
    RaceListNode *next;
    int key;
};

struct RaceListData {
    int count;
    int capacity;
    void **entries;
    void *listBounds[2];
    RaceListNode *head;
};

struct RaceEntryPayload {
    unsigned char entryState[0x2104];
    RaceSnapshotBlock block;
};

struct RaceEntryMeta {
    unsigned char carState[0x137c];
    RaceSnapshotBlock block;
};

struct RaceEntryObject {
    unsigned char links[0x18];
    RaceEntryMeta *meta;
};

struct RaceEntryTable {
    int count;
    int capacity;
    RaceEntryObject **items;
};

struct RaceEntryList {
    int settings[6];
    RaceEntryTable *table;
};

extern "C" {
void sortByRank__13RaceEntryBase(void *entries);
}

unsigned carBestLapTime(unsigned);
void parseLicenseTest(const char *name, int *group, int *test);
const char *raceCategoryPrefix(int category);

struct EntryCarSpec;
int failsStockRegulation(const EntryCarSpec *car);
int partRecord28Value16(const void *parts);
int partRecord29Value16(const void *parts);
int raceCategoryType(RaceDatabaseView *db, unsigned long key);
int regulationCarIndex(unsigned long id);
int regulationCategoryIndex(unsigned long id);

const int RACE_CATEGORY_DIRT = 2;
const int TIRE_GRADES = 13;
const int DIRT_TIRE_GRADE = 12;

namespace gt2k_menu {

void initLoggerRender();
class ShortmenuLicenseTarget;

// The two controls have the same embedded render and page layout.
struct ShortmenuDisplay {
    GameObject object;
    RootObject root;

    // Only the license render has a target.
    void setTarget(ShortmenuLicenseTarget *) __asm__("setTarget__Q29gt2k_menu22ShortmenuLicenseRenderPQ29gt2k_menu22ShortmenuLicenseTarget");
    void clearTarget() __asm__("clearTarget__Q29gt2k_menu22ShortmenuLicenseRender");
};

struct ShortmenuControl : public ControlBase {
    void *heap;
    ShortmenuDisplay render;
    char state[3660 - 660 - sizeof(RootObject)];
    const char *param;
    ShortmenuControl();
    void initPanel(const void *);
    void execute(const char *, int);
};

struct ShortmenuLicenseControl : public ControlBase {
    void *heap;
    ShortmenuDisplay render;
    char state[3660 - 660 - sizeof(RootObject)];
    const char *param;
    int sound, mode;
    ShortmenuLicenseControl();
    void releaseHeap();
    void initPanel(void *);
    void execute(void *, void *);
};

enum { HeapBytes = 0x40000 + 64 };

} // namespace gt2k_menu

namespace gt2k_race {

struct GridCar {
    char links[0x18];
    void *physics;
    int reserved;
    unsigned long key;
    char race[0x20e0 - 0x28];
    int gridIndex;
    char timing[0x18];
    int totalTime;

    unsigned bestLap() const { return carBestLapTime(reinterpret_cast<unsigned>(physics)); }
};

struct GridEntries {
    int count, capacity;
    GridCar **cars;
};

struct GridRace {
    char state[0x18];
    GridEntries *entries;
};

struct LapDisplay {
    static void split(unsigned time) {
        int minutes, seconds, millis;
        minutes = time / 60000;
        seconds = time / 1000 % 60;
        millis = time % 1000;
    }
};

struct LicenseFinish {
    unsigned time;
    char result[0x3c];
    int position;
};

struct RaceResultCarInfo {
    unsigned char state[0x1464];
    unsigned char finished;
    unsigned char lapHeader[0x4f];
    unsigned int bestLap;
};

struct RaceResultEntry {
    unsigned char links[0x10];
    RaceResultEntry *next;
    int finishState;
    RaceResultCarInfo *carInfo;
    unsigned int reserved;
    unsigned long long key;
    unsigned char raceState[0x20b8];
    int gridIndex;
    unsigned char driverOptions[0x18];
    unsigned int totalTime;

    unsigned int bestLap() const { return carBestLapTime(reinterpret_cast<unsigned>(carInfo)); }
};

struct RaceResultList {
    int count;
    int capacity;
    RaceResultEntry **entries;
    RaceResultEntry *listHead;
    RaceResultEntry *listTail;
    RaceResultEntry *at(int i) const { return entries[i]; }
    RaceResultEntry *first;
    RaceResultEntry *trailer;
};

struct RaceResultContext {
    int settings[6];
    RaceResultList *list;

    int count() const { return list->count; }
};

struct RaceResultRow {
    unsigned long long key;
    unsigned int totalTime;
    unsigned int bestLap;
    int didNotFinish;
    int tailPadding;
};

struct RaceResultTable {
    unsigned char menuHeader[0x38];
    RaceResultRow rows[1];
};

int loadDemoReplay(RaceSolitaire *race, const char *name);

static inline LicenseRecords *licenses() {
    return reinterpret_cast<LicenseRecords *>(&gt2k_game::getGameStatus()->licenseRecords);
}

} // namespace gt2k_race

// The split is still computed, but nothing shows it any more.
struct TestResultDisplay {
    static void split(unsigned int time) {
        int minutes, seconds, millis;
        minutes = time / 60000;
        seconds = time / 1000 % 60;
        millis = time % 1000;
    }
};

// A whole replay file, on the 64-byte boundary a disc read needs.
struct DemoReplayBuffer {
    unsigned char data[REPLAY_DATA_SIZE + 64];
    ~DemoReplayBuffer() {}
    void *aligned() { return reinterpret_cast<void *>((reinterpret_cast<int>(data) + 63) & ~63); }
};

namespace gt2k_menu {

int runShortMenu(ShortmenuDefinition *menu, ShortMenuTextState *text, int target, int flag, const char *param) {
    int size = HeapBytes;
    char *raw = static_cast<char *>(__builtin_alloca(size));
    text->mode = 1;
    g_shortMenuTextState = text;
    char *heap = reinterpret_cast<char *>((reinterpret_cast<int>(raw) + 63) & ~63);
    size -= heap - raw;
    ShortmenuControl control;
    control.initPanel(menu->panel);
    if (target) setShortmenuRenderTarget(reinterpret_cast<unsigned>(&control.render), target);
    control.param = param;
    playMenuSe(menu->sound, 0, 1);
    initLoggerRender();
    reinterpret_cast<ShortmenuControlOps *>(&control)->allocHeap(heap, size);
    control.execute(menu->name, flag);
    if (target) clearShortmenuRenderTarget(reinterpret_cast<unsigned>(&control.render));
    releaseShortmenuHeap(reinterpret_cast<unsigned>(&control));
    setPageMode(1);
    reinterpret_cast<ShortmenuPageOps *>(&control)->releasePage();
    g_shortMenuTextState = 0;
    gameAudio::stopPlayback();
    return text->mode;
}

int runLicenseShortMenu(ShortmenuDefinition *menu, ShortMenuTextState *text, int target,
                        void *arg, const char *param, int single) {
    int size = HeapBytes;
    char *raw = static_cast<char *>(__builtin_alloca(size));
    text->mode = 1;
    g_shortMenuTextState = text;
    char *heap = reinterpret_cast<char *>((reinterpret_cast<int>(raw) + 63) & ~63);
    size -= heap - raw;
    ShortmenuLicenseControl control;
    control.initPanel(const_cast<char *>(menu->panel));
    if (target) control.render.setTarget(reinterpret_cast<ShortmenuLicenseTarget *>(target));
    control.param = param;
    control.sound = menu->sound;
    if (single) control.mode = 1;
    initLoggerRender();
    ShortmenuLicensePageOps *page = reinterpret_cast<ShortmenuLicensePageOps *>(&control);
    page->allocHeap(heap, size);
    control.execute(const_cast<char *>(menu->name), arg);
    if (target) control.render.clearTarget();
    control.releaseHeap();
    setPageMode(1);
    page->releasePage();
    g_shortMenuTextState = 0;
    return text->mode;
}

} // namespace gt2k_menu

int RaceListOwner::findIndex(int key) const {
    RaceListData *d = data;
    int i = 0;
    int n = d->count;
    RaceListNode *node = d->head;
    for (; i < n; i++, node = node->next) {
        if (node->key == key) {
            break;
        }
    }
    return i;
}

namespace gt2k_race {

void rankByPower(GridRace *race) {
    int count = race->entries->count;
    int *rank = new int[count];
    int *taken = new int[count];
    float *ratio = new float[count];
    int i;
    for (i = 0; i < count; ++i) {
        taken[i] = 0;
        rank[i] = 0;
        ratio[i] = 0.0f;
    }
    for (i = 0; i < count; ++i) {
        ShowRoomCar car;
        EngineCondition condition;
        car.setup(reinterpret_cast<CarEquipments *>(&race->entries->cars[i]->key), &condition);
        int rpm;
        int weight = reinterpret_cast<short *>(&car)[21];
        ratio[i] = weight / car.peakPower(&rpm, 0x7073, 0);
    }
    for (i = 1; i < count; ++i) {
        for (int j = i + 1; j < count; ++j) {
            if (ratio[i] != ratio[j]) {
                if (ratio[i] > ratio[j])
                    ++rank[i];
                else
                    ++rank[j];
            }
        }
    }
    race->entries->cars[0]->gridIndex = count - 1;
    for (i = 1; i < count; ++i) {
        int slot = rank[i];
        while (taken[slot] == 1)
            ++slot;
        race->entries->cars[i]->gridIndex = slot;
        taken[slot] = 1;
    }
    __builtin_delete(rank);
    __builtin_delete(taken);
    __builtin_delete(ratio);
}

void rankByTime(GridRace *race) {
    int count = race->entries->count;
    if (race->entries->cars[0]->bestLap() >= 359999999)
        return;
    int i;
    for (i = 0; i < count; ++i) {
        LapDisplay::split(race->entries->cars[i]->bestLap());
    }
    int *rank = new int[count];
    int *taken = new int[count];
    for (i = 0; i < count; ++i) {
        taken[i] = 0;
        rank[i] = 0;
    }
    for (i = 0; i < count; ++i) {
        for (int j = i + 1; j < count; ++j) {
            if (race->entries->cars[i]->bestLap() != race->entries->cars[j]->bestLap()) {
                if (race->entries->cars[i]->bestLap() > race->entries->cars[j]->bestLap())
                    ++rank[i];
                else
                    ++rank[j];
            }
        }
    }
    for (i = 0; i < count; ++i) {
        int slot = rank[i];
        while (taken[slot] == 1)
            ++slot;
        race->entries->cars[i]->gridIndex = slot;
        taken[slot] = 1;
    }
    __builtin_delete(rank);
    __builtin_delete(taken);
}

int recordLicenseFinish(LicenseFinish *finish, const char *name, int *category, int *flags) {
    LapDisplay::split(finish->time);
    if (finish->position <= 0)
        return -1;
    int medal = -1;
    switch (finish->position) {
    case 2: medal = 0; break;
    case 3: medal = 1; break;
    case 4: medal = 2; break;
    }
    int group, test;
    parseLicenseTest(name, &group, &test);
    int index;
    switch (group) {
    case 9: index = 0; break;
    case 10: index = 1; break;
    case 11: index = 2; break;
    case 12: index = 3; break;
    case 13: index = 4; break;
    case 14: index = 5; break;
    default: index = -1; break;
    }
    *category = index;
    int gold = licenses()->allGold(index);
    int complete = licenses()->complete(index, 0);
    licenses()->improve(index, test, medal);
    if (licenses()->complete(index, 0) && !complete)
        *flags |= 1;
    if (licenses()->allGold(index) && !gold)
        *flags |= 2;
    return medal;
}

} // namespace gt2k_race

namespace gt2k_menu {

void improveCourseRank(int rank, int course) {
    CourseRanks *ranks = reinterpret_cast<CourseRanks *>(
        reinterpret_cast<unsigned char *>(gt2k_game::getGameStatus()) + 0x23510);
    ranks->improve(course, rank);
}

} // namespace gt2k_menu

char *copyLowercase(char *dst, const char *src) {
    strcpy(dst, src);
    int len = (int)strlen(dst);
    for (int i = 0; i < len && dst[i] != '\0'; i++) {
        unsigned char c = (unsigned char)dst[i];
        if (c >= 'A' && c <= 'Z') {
            dst[i] = c + 32;
        }
    }
    return dst;
}

void RaceRecordHolder::storeToEntry(RaceEntryList *list, int index) const {
    RaceEntryPayload *dst = (RaceEntryPayload *)list->table->items[index];
    dst->block = block;
}

int RaceRecordHolder::loadFromEntry(RaceEntryList *list, int index) {
    RaceEntryObject *entry = list->table->items[index];
    RaceEntryMeta *meta = entry->meta;
    block = meta->block;
    return meta->block.words[0] - ((RaceEntryPayload *)entry)->block.words[0];
}

namespace gt2k_menu {

// Opens the memory card dialog for a race's replay, ghost or game save, named after the race code.
void showRaceRecord(int mode, unsigned long courseKey, unsigned long carKey, void *raceCode, void *race) {
    RaceRecordCode code;
    RaceCategory category;
    int index = -1;
    parseRaceCode((const char *)raceCode, &category, &index);
    code.prefix = raceCategoryPrefix(category);
    code.index = index;
    code.category = category;
    switch (mode) {
    case RECORD_DIALOG_SAVE_REPLAY: case RECORD_DIALOG_SAVE_GHOST: case RECORD_DIALOG_SAVE_GAME: {
        CourseArena *arena = lendCourseArena(race);
        void *storage = arena->alloc();
        runRecordDialog(mode, courseKey, carKey, &code, storage, arena->capacity(), category, index, 0);
        arena->free(storage);
        break;
    }
    case RECORD_DIALOG_LOAD_GHOST:
    default:
        runRecordDialog(mode, courseKey, carKey, &code, 0, 0, category, index, 0);
        break;
    }
}

} // namespace gt2k_menu

namespace gt2k_race {

void buildRaceResults(RaceResultContext *ctx, RaceResultTable *out, int checkFinish) {
    sortByRank__13RaceEntryBase(ctx->list);
    RaceResultEntry *entry = ctx->list->first;
    RaceResultRow row;
    reinterpret_cast<RaceTimeState *>(&row)->reset();
    int i;
    for (i = 0; i < ctx->list->count; i++) {
        row.key = entry->key;
        if (entry->carInfo->finished != 0) {
            row.bestLap = entry->carInfo->bestLap;
        } else {
            row.bestLap = 0x157529ff;
        }
        if (checkFinish != 0) {
            if (entry->finishState == 0) {
                row.didNotFinish = 1;
            } else {
                row.didNotFinish = 0;
            }
        }
        row.totalTime = entry->totalTime;
        out->rows[i] = row;
        entry = entry->next;
    }
}

void buildGridResults(RaceResultContext *ctx, RaceResultTable *out, int hideBestLap) {
    RaceResultRow row;
    reinterpret_cast<RaceTimeState *>(&row)->reset();
    for (int i = 0; i < ctx->count(); ++i) {
        row.key = ctx->list->at(i)->key;
        int place = ctx->list->at(i)->gridIndex;
        if (hideBestLap) {
            row.bestLap = 0x157529ff;
        } else {
            row.bestLap = ctx->list->at(i)->bestLap();
        }
        row.totalTime = ctx->list->at(i)->totalTime;
        if (i == 0) {
            row.didNotFinish = 1;
        } else {
            row.didNotFinish = 0;
        }
        out->rows[place] = row;
    }
}

void buildSeriesResults(RaceResultContext *ctx, RaceResultTable *out, ChampionshipProgress *series) {
    RaceResultRow row;
    reinterpret_cast<RaceTimeState *>(&row)->reset();
    SeriesResultCar car;
    for (int i = 0; i < ctx->list->count; ++i) {
        car = series->competitor(i);
        row.key = car.equipment.key;
        row.totalTime = car.points;
        row.didNotFinish = car.player;
        out->rows[i] = row;
    }
}

} // namespace gt2k_race

// Prints the passcode that proves a machine test result: the car, course and
// tires it was set with, the result itself and which test it was.
void gt2k_game::encodeTestRecord(char *out, unsigned int result, const MachineTestCar *car,
                                 unsigned long category, int test, const char *name) {
    PasscodeRecord record;
    ShowRoomCar showRoom;
    CarEquipments *equipment = reinterpret_cast<CarEquipments *>(
        const_cast<unsigned long *>(&car->carId));
    showRoom.setup(equipment, const_cast<EngineCondition *>(&car->condition));
    record.fields[0] = PASSCODE_REGION;
    record.fields[1] = regulationCarIndex(car->carId);
    record.fields[2] = regulationCategoryIndex(category);
    record.fields[3] = failsStockRegulation(reinterpret_cast<const EntryCarSpec *>(equipment));
    int rpm;
    record.fields[4] = showRoom.peakPower(&rpm, 0x7073, 0);
    record.fields[5] = reinterpret_cast<const short *>(&showRoom)[21];
    record.fields[6] = test;
    record.fields[7] = result;
    record.name = name;
    int grade = partRecord28Value16(equipment);
    if (grade >= TIRE_GRADES) grade -= TIRE_GRADES;
    record.fields[8] = grade;
    grade = partRecord29Value16(equipment);
    if (grade >= TIRE_GRADES) grade -= TIRE_GRADES;
    record.fields[9] = grade;
    MenuRaceDb db;
    if (raceCategoryType(db.view(), category) == RACE_CATEGORY_DIRT)
        record.fields[9] = record.fields[8] = DIRT_TIRE_GRADE;
    if (test != MACHINE_TEST_CODE_MAX_SPEED)
        TestResultDisplay::split(result);
    memset(out, 0, 32);
    formatPasscode(record, out, 30);
}

// Reads a named demo and hands its replay to the race, whose first entry takes
// on the options the demo was driven with.
int gt2k_race::loadDemoReplay(RaceSolitaire *race, const char *name) {
    char path[128];
    DemoReplayBuffer buffer;
    Serialize::Header *archive = static_cast<Serialize::Header *>(buffer.aligned());
    char *payload = reinterpret_cast<char *>(archive);
    formatDemoPath(path, name);
    if (!readDatabaseFile(path, payload, REPLAY_DATA_SIZE, 1, &databaseIoContext))
        return 0;
    // Only the common archive decoding is used here, not the setting itself.
    SettingArchive decoder;
    decoder.verifyAndDecode(archive);
    payload += archive->hdrSize;
    ReplayHeader *replay = reinterpret_cast<ReplayHeader *>(payload);
    setDriverTireGrade(reinterpret_cast<unsigned int>(race->organization),
                       replay->cars[0].driverOptions[REPLAY_DRIVER_TIRE_GRADE], 0);
    setDriverAutomatic(reinterpret_cast<unsigned int>(race->organization),
                       replay->cars[0].driverOptions[REPLAY_DRIVER_AUTOMATIC] != 0, 0);
    setDriverGhost(reinterpret_cast<unsigned int>(race->organization),
                   replay->cars[0].driverOptions[REPLAY_DRIVER_GHOST] != 0, 0);
    setDriverHuman(reinterpret_cast<unsigned int>(race->organization),
                   replay->cars[0].driverOptions[REPLAY_DRIVER_HUMAN], 0);
    race->loadReplayInput(replay);
    return 1;
}

ShortMenuTextState *g_shortMenuTextState = 0;

namespace gt2k_race {

void selectRaceByCode(const char *code) {
    RaceDataBase race;
    race.select(carDatabaseKey(code));
}

} // namespace gt2k_race

void RaceTimeState::reset() {
    gt2k_race::RaceResultRow *row = reinterpret_cast<gt2k_race::RaceResultRow *>(this);
    row->didNotFinish = 0;
    row->key = 0;
    row->totalTime = 0;
    row->bestLap = 359999999;
}
