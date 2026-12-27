#include <new>
#include "core/garage/car_color_database.h"
#include "core/garage/race_mode_database.h"
#include "core/graphics/vram.h"
#include "core/menu/game_status_owner.h"
#include "core/menu/records_menu_arg.h"
#include "core/race/race_course.h"
#include "core/system/control_registry.h"
#include "core/system/pdistd_heap.h"
#include "core/system/race_iop_load_modules.h"
#include "core/system/video_mode.h"
#include "gt3/edition.h"
#include "core/menu/operator_base.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#include "core/system/unit_arena_64.h"
#include "core/menu/operator_list.h"

extern int raceStartupFlags[];
int defaultWidescreen();

namespace pdistd { void initClockSema(); }
namespace gameAudio { void initialize(); }

struct FontDisplay;
extern FontDisplay hudFontDisplay;
extern char g_regulationDatabase[];
void startGameObjectThread(int waitForStart);
void resumeGameObjects();
void initializeLoadWorker(int mode);
void loadDisplayFont(FontDisplay *, const char *);
void loadTextBuffer(FontDisplay *, const char *);
void setRaceHeap(void *, unsigned);
void initializeLinkPorts();
void createCarPreviewManager();
void loadRealtimeText();
void indexCarProfiles();
void indexCourseFiles();
void initializeCourseDatabase();
extern void releaseRaceMenuHeap();
extern void releaseTireResources();
extern void destroyModelPool();

namespace gt2k_game {
void ensureGameStatus();
}

extern "C" {
void createModelPool__Fv();
void allocateGhostPool(void *a, int b);
void loadTireResources(const char *path);
void allocateRaceMenuHeap__Fv();
void releaseGhostPool();
void pglInit(int mode);
void pglInitDisplay(int, int, int, int);
void selectDisplayFont(FontDisplay *, const char *);
void scaleDisplayText(FontDisplay *display, float x, float y);
void loadParameterDatabase(void *db);
void loadShowroomCameraTables(void);
void resetFileLoads();
}

void allocateRaceSubsystems(void *ghostArg, int ghostMode) {
    RaceCourse::allocateArena();
    createModelPool__Fv();
    allocateGhostPool(ghostArg, ghostMode);
    RaceCourse::loadCameras();
    loadTireResources("race/brake.bin");
    allocateRaceMenuHeap__Fv();
}

namespace gt2k_menu {

void releaseRaceSubsystems() {
    releaseRaceMenuHeap();
    releaseTireResources();
    RaceCourse::freeCameras();
    releaseGhostPool();
    destroyModelPool();
    RaceCourse::freeArena();
}

} // namespace gt2k_menu

static inline void selectSystemFont() {
    selectDisplayFont(&hudFontDisplay, "sw_12");
}

void RaceIOPLoadModules::initialize(int hot) {
#if GT3_SDK_224
    pdistd::initClockSema();
#endif
    const int mode = VideoMode;
    if (hot) {
        pglInitDisplay(1, 1, mode, 0);
        startGameObjectThread(1);
    } else {
        pglInit(mode);
    }
    gGraphicsMemory.setupBuffers();
    load();
    initializeLoadWorker(reinterpret_cast<int>("gt3.vol"));
    loadRealtimeText();
    controlRegistry.initialize();
    loadDisplayFont(&hudFontDisplay, "font/system.fnt");
    loadTextBuffer(&hudFontDisplay, "font/system.kf");
    selectSystemFont();
    scaleDisplayText(&hudFontDisplay, 1.0f, 1.0f);
    gameAudio::initialize();
    loadParameterDatabase(g_regulationDatabase);
    g_carColorDatabase.load();
    raceModeDatabase.load();
    indexCarProfiles();
    indexCourseFiles();
    setRaceHeap(pdistd::malloc(0x22000), 0x22000);
    initializeLinkPorts();
    resetFileLoads();
    initializeCourseDatabase();
    createCarPreviewManager();
    gt2k_game::ensureGameStatus();
    loadShowroomCameraTables();
    gt2k_game::getGameStatusOwner()->clear();
    reinterpret_cast<gt2k_game::GameStatusHolder *>(gt2k_game::getGameStatusOwner())->ensureStatus();
    resumeGameObjects();
}

void startRaceModules(int argc, char **argv) {
    int hot = 0;
    if (argc > 1)
        hot = strcmp(argv[1], "hot") == 0;
    RaceIOPLoadModules modules;
    modules.initialize(hot);
    if (defaultWidescreen())
        raceStartupFlags[0] = 1;
}
