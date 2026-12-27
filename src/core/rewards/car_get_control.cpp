#include <new>
#include "core/menu/operator_base.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#include "core/menu/records_menu_arg_type.h"
#include "core/garage/reguration_result.h"
#include "core/system/unit_arena_64.h"
#include "core/menu/operator_list.h"
#include "core/menu/smart_index_double_range.h"
#include "core/hud/prize_model_context_types.h"
#include "core/menu/paged_control_base.h"
#include "core/rewards/prize_control_base_type.h"
#include "core/camera/menu_car_camera.h"
#include "car_get_control.h"
#include "the_car.h"

namespace gt2k_menu {

class EventNameItem : public Item {
public:
    EventNameItem(const char *name, void *resources, void *rect) : Item(name, resources, rect) {}
};

} // namespace gt2k_menu
#include "core/garage/award_list.h"
#include "core/garage/course_catalog.h"
#include "core/garage/garage_random.h"
#include "core/garage/record_data.h"
#include "core/graphics/model_layout.h"
#include "core/graphics/model_resource.h"
#include "core/menu/ending_movie.h"
#include "core/menu/menu_entry.h"
#include "core/menu/menu_se.h"
#include "core/rewards/saved_game.h"
#include "core/rewards/trophy_selection.h"
#include "core/system/database_io.h"
#include "core/system/pdistd_heap.h"
#include "core/system/pdistd_random.h"
#include "core/system/video_mode.h"

void allocShortmenuHeap(void *memory, int size);
void freeShortmenuHeap();
char *buildEntryProfile(unsigned long key, char *path, int variant);
int getTexSlotValue(TexSlot *slot);
gt2k_menu::Item *createScriptedItem(int, const void *arg, int, const void *data);

extern "C" {
unsigned long carDatabaseKey(const char *name);
}

namespace gameAudio {
void stopPlayback();
}

struct TuningGarage;

int garageCarCount(const TuningGarage *garage) __asm__("savedGarageCarCount__FUi");
void awardGarageCar(TuningGarage *garage, const char *name, unsigned color);

unsigned eventGroupField(const CourseCatalog *catalog, const char *key, int index);
#if GT3_REGION_HIDDEN_CARS
const char *eventCarCode(const CourseCatalog *catalog, const char *key, int index, int *changed);
#else
const char *eventCarCode(const CourseCatalog *catalog, const char *key, int index);
#endif

static inline CourseCatalog *courseCatalog() {
    return reinterpret_cast<CourseCatalog *>(getCourseDatabase());
}

static inline TuningGarage *tuningGarage() {
    return reinterpret_cast<TuningGarage *>(gt2k_game::getGameStatus());
}

namespace gt2k_menu {

struct CarGetMessageState;
struct CarGetPage;

extern MenuEntry_24 g_carGetRecords[4];

void initLoggerRender();
int launchNotCarGet();
Item *createCarGetMessage(CarGetMessageState *page, unsigned resources, int, unsigned id);
extern "C" Item *createCarsItem(CarGetPage *page, unsigned resources, int, unsigned id);

// The Japanese release reports success alone and draws the color from the
// general random stream; later releases return the car code and use the garage's.
#if GT3_GARAGE_RANDOM_STREAM
typedef const char *AwardCarResult;
#define CARS_LOADED(state) ((state) == 1)
#else
typedef int AwardCarResult;
#define CARS_LOADED(state) (state)
#endif

enum {
    GARAGE_CAPACITY = 200,
    CAR_BLOCK_SIZE = 0xc8000,
    PRIZE_IMAGE_SIZE = 0x19000,
    PAGE_HEAP_SIZE = 0x80000
};

extern "C" AwardCarResult loadAwardCar(const char *code, ModelBlockOwner *block, unsigned color,
                                    AwardCarModel *out) {
    AwardCarSpec spec;
    if (spec.setCarId(carDatabaseKey(code)) != 1) return 0;
    char path[64];
    buildEntryProfile(spec.carId(), path, 2);
    readDatabaseFile(path, block, 0xc8000, 1, &databaseIoContext);
    block->fixup();
    ModelResource *model = block->model;
    unsigned index = 0;
    if (color != ~0U) {
        spec.setColorId(color);
        index = spec.colorIndex;
    }
    unsigned count = 0;
    if (model->textures && model->textures[0])
        count = getTexSlotValue(model->textures[0]);
    if (color == ~0U || index >= count) {
        float random = awardRandomFloat();
        index = static_cast<int>(count * random + 0.5f);
        if (index >= count) index = 0;
    }
    spec.setColorIndex(index);
    out->code = code;
    out->block = block;
    out->modelId = spec.modelId();
    out->colorIndex = spec.colorIndex;
    out->colorId = spec.color;
#if GT3_GARAGE_RANDOM_STREAM
    return code;
#else
    return 1;
#endif
}

const char *eventTypeName(const signed char &reason) {
    switch (reason) {
    case 0:
        return "solo_race_clear";
    case 1:
        return "championship_win";
    case 2:
        return "enduro_win";
    case 3:
        return "license_b_all_gold";
    case 4:
        return "license_a_all_gold";
    case 5:
        return "license_ib_all_gold";
    case 6:
        return "license_ia_all_gold";
    case 7:
        return "license_s_all_gold";
    case 8:
        return "license_r_all_gold";
    case 9:
        return "arcade_easy_complete";
    case 10:
        return "arcade_normal_complete";
    case 11:
        return "arcade_hard_complete";
    case 12:
        return "arcade_pro_complete";
    case 13:
        return "gtmode_beginner_complete";
    case 14:
        return "gtmode_ama_complete";
    case 15:
        return "gtmode_pro_complete";
    case 16:
        return "gtmode_dirt_complete";
    case 17:
        return "gtmode_enduro_complete";
    case 18:
        return "achieve50";
    case 19:
        return "achieve75";
    case 20:
        return "achieve100";
    case 21:
        return "gtmode_complete";
    case 22:
        return "arcade_complusoly_complete";
    default:
        return "";
    }
}

extern const char g_carGetPageTable[] = "menu/car_get.mbl";

void CarGetControl::loadPage() {
    loadControlPage(&m_pageManager, g_carGetPageTable);
}

void CarGetControl::unloadPage() {
    unloadControlPage(&m_pageManager);
}

void CarGetControl::init() {
    initLoggerRender();
    registerControllers();
    onUpdate();
    m_render.initRoot();
    m_render.setClearMode(1, 0);
    m_render.setFadeEnabled(0);
    m_pageManager.reset(m_render.getRoot(), 0);
    m_pageManager.setRecordsInline(reinterpret_cast<PageRecord *>(g_carGetRecords), 4, reinterpret_cast<int>(this));
    m_pageManager.setEventsInline(0, 0, this);
    g_loggerRenderFlagA = 0;
    g_loggerRenderFlagB = 0;
}

void CarGetControl::finish() {
    gameAudio::stopPlayback();
    updateControl(&m_pageManager);
    setPageMode(2);
    m_render.termRoot();
    unregisterControllers();
}

void CarGetControl::runPage() {
    int messageShown = 0;
    playMenuSe(25, 0, 0);
    onUpdate();
    navigation()->open("car_get", 0);
    navigation()->enter(0);
    while (!m_pageManager.isDone() && !finished) {
        stepGarageRandomIfSupported();
        if (revealed && !messageShown) {
            messageShown = 1;
            Object *message = findNamedPageItem(m_pageManager.getResources(), "after", 0);
            if (message != 0) {
                message->attachTo(m_pageManager.getRoot());
                setPageMode(1);
            }
        }
        navigation()->update();
        onUpdate();
    }
    navigation()->close();
}

void CarGetControl::execute() {
    loadPage();
    init();
    runPage();
    finish();
    unloadPage();
}

// Awards every car the finished event earned, drawing one where an award offers several.
int playRaceEndingTrigger(const char *code, int place) {
    int most = 0;
    shuffleGarageRandomIfSupported();
    float odds[MAX_AWARD_CARS] = { 1.0f, 1.0f, 1.0f, 1.0f };
    AwardList awards;
    collectAwards(&awards, code, place);
    int awardCount = awards.size();
    if (awardCount <= 0) return 0;

    int i;
    for (i = 0; i < awardCount; ++i) {
        const char *key = awards.key(i);
        int cars = courseCatalog()->eventCount(key);
        if (cars > most) most = cars;
    }
    if (most < 1 || most > MAX_AWARD_CARS) return 0;

    ModelBlockOwner *blocks[MAX_AWARD_CARS] = { 0 };
    void *memory = pdistd::memalign(64, most * CAR_BLOCK_SIZE + PRIZE_IMAGE_SIZE);
    if (!memory) return 0;
    for (i = 0; i < most; ++i) {
        if (i == 0)
            blocks[0] = static_cast<ModelBlockOwner *>(memory);
        else
            blocks[i] = reinterpret_cast<ModelBlockOwner *>(
                reinterpret_cast<char *>(blocks[i - 1]) + CAR_BLOCK_SIZE);
    }
    void *image = reinterpret_cast<char *>(blocks[most - 1]) + CAR_BLOCK_SIZE;
    void *heap = pdistd::memalign(64, PAGE_HEAP_SIZE);
    if (!heap) {
        pdistd::free(memory);
        return 0;
    }
    readDatabaseFile("menu/prize_get.img", image, PRIZE_IMAGE_SIZE, 1, &databaseIoContext);

    for (i = 0; i < awardCount; ++i) {
        if (garageCarCount(tuningGarage()) >= GARAGE_CAPACITY) {
            launchNotCarGet();
            setPageMode(1);
            continue;
        }
        signed char reason = awards.reason(i);
        if (!isAwardReason(reason)) continue;

        allocShortmenuHeap(heap, PAGE_HEAP_SIZE);
        AwardCarModel models[MAX_AWARD_CARS];
        int loaded = 1;
        const char *key = awards.key(i);
        int cars = courseCatalog()->eventCount(key);
        for (int car = 0; car < cars; ++car) {
#if GT3_REGION_HIDDEN_CARS
            // A car swapped for this region has no color of its own in the event.
            unsigned color = ~0U;
            int changed = 0;
            const char *carCode = eventCarCode(courseCatalog(), key, car, &changed);
            if (changed != 1) color = eventGroupField(courseCatalog(), key, car);
#else
            const char *carCode = eventCarCode(courseCatalog(), key, car);
            unsigned color = eventGroupField(courseCatalog(), key, car);
#endif
            odds[car] = courseCatalog()->eventValue(key, car);
            if (odds[car] < 1.0f) odds[car] = 1.0f;
#if GT3_GARAGE_RANDOM_STREAM
            if (!loadAwardCar(carCode, blocks[car], color, &models[car])) {
                loaded = 0;
                break;
            }
#else
            loaded = loadAwardCar(carCode, blocks[car], color, &models[car]);
            if (loaded != 1) break;
#endif
            setPageMode(1);
        }
        if (CARS_LOADED(loaded)) {
            CarGetControl ctrl(cars, models, image, odds, reason);
            ctrl.execute();
            setPageMode(1);
            const AwardCarModel &won = ctrl.awards[ctrl.selection];
            awardGarageCar(tuningGarage(), won.code, won.colorId);
            if (cars == 1) savedGame()->courseFlags.mark(key);
        }
        freeShortmenuHeap();
    }
    pdistd::free(memory);
    pdistd::free(heap);
    return 1;
}

int playUnlockedEndingMovies(const char *race, int place) {
    int result = playRaceEndingTrigger(race, place);
    int playShort = 0;
    int playLong = 0;
    CourseRanks *ranks = &savedGame()->courseRanks;
    if (ranks->meetsFirst() != 0) {
        playShort = (savedGame()->status.playedShortEnding == 0);
    }
    if (ranks->meetsSecond() != 0 || ranks->meetsThird() != 0) {
        playLong = (savedGame()->status.playedLongEnding == 0);
    }
    if (playShort != 0) {
        EndingMovie movie("stream/ending_short_full.pss");
        playMenuMovie(&movie);
        setPageMode(2);
        savedGame()->status.playedShortEnding = 1;
    }
    if (playLong != 0) {
        EndingMovie movie("stream/ending_long_full.pss");
        playMenuMovie(&movie);
        setPageMode(2);
        savedGame()->status.playedLongEnding = 1;
    }
    return result;
}

static inline Item *createEventNameItem(CarGetControl *control, void *resources, int, void *rect) {
    EventNameItem *item = new EventNameItem(control->eventName, resources, rect);
    return item;
}

// Items of the prize car page, looked up by name.
MenuEntry_24 g_carGetRecords[4] __attribute__((section(".bss"))) = {
    MenuEntry_24("blink", (void *)createScriptedItem),
    MenuEntry_24("car_get_message", (void *)createCarGetMessage),
    MenuEntry_24("eventname", (void *)createEventNameItem),
    MenuEntry_24("render_model", (void *)createCarsItem),
};

} // namespace gt2k_menu
