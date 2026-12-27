#include <new>
#include "core/garage/grouped_records.h"
#include "core/garage/record_data.h"
#include "core/menu/arcade_args.h"
#include "core/menu/operator_base.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#include "core/menu/records_menu_arg_type.h"
#include "core/menu/menu_session.h"
#include "core/race/race_database.h"
#include "core/race/race_mode_registry.h"
#include "core/race/replay_header.h"
#include "core/system/language_info.h"
#include "core/system/pdistd_heap.h"
#include "core/system/port_flags.h"
#include "core/system/video_mode.h"
#include "core/system/virtual_slot.h"
#include "game/RaceReplayInformation.h"
#include "game/RaceSolitaire.h"
#include "gt3/edition.h"
#include "core/menu/race_record_dialog.h"
#include "core/garage/reguration_result.h"
#include "core/system/unit_arena_64.h"
#include "core/race/race_camera_base.h"
#include "core/hud/race_display_types.h"
#include "core/hud/race_hud_types.h"
#include "core/menu/operator_list.h"
#include "core/race/race_menu_button.h"
#include "core/race/race_pause.h"
#include "core/race/replay_pause.h"
#include "core/race/result_bars.h"
#define GT3_EMIT_RACE_BATTLE_RTTI 1
#include "core/race/link_battle_info.h"

enum {
    RaceBattle8Rtti = sizeof(RaceBattleT<8>),
};

#include "core/menu/smart_index_double_range.h"
#include "core/menu/shortmenu_control_type.h"

extern "C" {
int setPageMode(int mode);
int linkedPortCount();
int localPortIndex();
void selectRaceInfo(void *info, unsigned long race);
void select__18SinglePlayerCourseUl(void *, unsigned long);
void *savedGarageSelectedCar__FUi(void *status);
void updateRiddenCar__FP12TuningGarageUx(void *car, void *status);
}

void startRaceModules(int argc, char **argv);
void runReplayTheater(int direct);
void allocateRaceSubsystems(void *ghostArg, int ghostMode);
#if !GT3_RACE_RETRY_PARAMETER
void runDemoRace(void *, int);
#else
void runRaceWithRetry(void *, int, int);
#endif
void destroyReplayRace(RaceReplayInformation *, RaceBase *race, int freeMemory);
int hasGhostRecordData(unsigned int input);
int raceCategoryType(RaceDatabaseView *db, unsigned long key);
int courseCatalogDemoCount(unsigned);
const char *courseCatalogDemoEvent(unsigned, unsigned);
const char *courseCatalogDemoCourse(unsigned, unsigned);
const char *courseCatalogDemoCar(unsigned, unsigned);
int courseCatalogDemoPosition(unsigned, unsigned);
int courseCatalogDemoRequired(unsigned, unsigned);
int courseCatalogDemoOption(unsigned);
int savedGarageHasSuperLicense(unsigned);
unsigned long setRaceSelectionSlot(unsigned);
PortFlags *mappedPortFlags(int port);
void raceInfoSetWord48(unsigned int param_0, unsigned int param_1);
void raceOrgSelectCourse(RaceOrganization *org, unsigned long courseId);

namespace gameAudio {
void stopPlayback();
}

namespace pdistd {
int printf(const char *format, ...);
}

// Destructors take an implicit mode parameter on both normal and unwind paths;
// alias them to the existing free-function ABI names.
__asm__("_$_Q29gt2k_menu8DemoRace = race_arcade_demo_dtor__FPvi");
__asm__("_$_Q29gt2k_menu12DemoRaceInfo = race_arcade_demo_info_dtor__FPvi");
__asm__("_$_Q29gt2k_menu14LinkBattleRace = destroyLinkBattleMode__FPvi");
__asm__("_$_14LinkBattleInfo = destroyLinkBattleInfo__FP14RaceInfoHeaderi");

namespace gt2k_menu {

struct RaceRecordCode;
int runRecordDialog(int mode, unsigned long courseKey, unsigned long carKey, RaceRecordCode *code,
                    void *memory, int capacity, int category, int index, void *selection);
int launchMcWarning();
void playMenuMovie(const void *movie);
void applyLanguageSelection(int language);
int readSavedLanguage();
void runLanguageMenu();
int runGtModeMenu();
int launchNextDemo();
void launchArcade();
void launchArcadeChampionship(void *args);
void launchArcadeSingle();
void launchArcadeAlternate();
void launchSelectedDemo();
void launchLicenseTest();
void launchMachineTest();
void launchGtMode();
void runSavedLogger();
int runOptionMenu();
void releaseRaceSubsystems();
const char *arcadeClassName(int selection);
int runArcadeSessions(ArcadeArgs *args);
void runGtModeEvent(void *args, int mode);
int runArcadeChampionship(void *saved);
int runArcadeRace();
void runArcadeRace(ArcadeArgs *args);
void runTimeTrial(ArcadeArgs *args);
int runSplitBattle(ArcadeArgs *args);
int runLicenseTest();
int runMachineTest();

struct OpeningMovie {
    const char *path;
    int width, height, opening, video, audio;

    explicit OpeningMovie(const char *file)
        : path(file), width(640), height(VideoHeight), opening(1), video(1), audio(1) {}
};

struct LaunchRaceState {
    unsigned char pad00[0x44];
    unsigned char field44[0x40];
    unsigned char field84[0x48];
    int mode;
};

struct LaunchGameOptions {
    unsigned char pad00[0x24];
    int freeRunToggle;
};

struct GtModeLaunchArgs {
    int field00;
    void *field04;
    void *field08;
    int field0c;
    int field10;
    int field14;
    int field18;
    int field1c;
    int field20;
    int field24;
    int field28;
    int field2c;
    int field30;
    int field34;
    int field38;
};

struct DemoOrganization {
    char state[124];
    int demo;
    char raceData[2240 - 128];
    const VirtualSlot *vtable;
    void destroy() {
        const VirtualSlot &slot = vtable[1];
        reinterpret_cast<void (*)(void *, int)>(slot.function)(
            reinterpret_cast<char *>(this) + slot.adjust, 3);
    }
};

struct DemoRaceInfo {
    char settings[80];
    int option;
    char entries[600 - 84];
    unsigned long car;
    int position;

    DemoRaceInfo() __asm__("race_arcade_demo_info_ctor__FPv");
    ~DemoRaceInfo();
};

DemoOrganization *createDemoOrganization(DemoRaceInfo *) __asm__("createOrganization__C15RaceInfoBuilder");

struct DemoRace {
    void *dispatch;
    DemoOrganization *organization;
    char raceState[0x9794 - 8];
    int result;
#if !GT3_LARGE_DIAL_BUFFERS
    char display[0x31d80 - 0x9798];
#else
    char display[0x34d80 - 0x9798];
#endif
    DemoRace() __asm__("__14RaceArcadeDemo");
    ~DemoRace();
    int outcome() const { return result; }
    void run() {
#if !GT3_RACE_RETRY_PARAMETER
        runDemoRace(this, 2);
#else
        runRaceWithRetry(this, 2, 1);
#endif
    }
};

struct ModeStatus {
    char state[204];
    int mode;
};

static inline char *statusBytes() {
    return reinterpret_cast<char *>(gt2k_game::getGameStatus());
}

static inline int savedLanguage() {
    return *reinterpret_cast<int *>(statusBytes() + 0xd0);
}

static inline int *savedChampionship() {
    return reinterpret_cast<int *>(statusBytes() + 0x2ef28);
}

static inline LaunchRaceState *getRaceState() {
    unsigned char *base = reinterpret_cast<unsigned char *>(gt2k_game::getGameStatus());
    return reinterpret_cast<LaunchRaceState *>(base + 0x307c8);
}

static inline LaunchGameOptions *getGameOptions() {
    unsigned char *base = reinterpret_cast<unsigned char *>(gt2k_game::getGameStatus());
    return reinterpret_cast<LaunchGameOptions *>(base + 0x2ff38);
}

static inline unsigned demoDatabase() {
    return reinterpret_cast<unsigned>(getCourseDatabase());
}

static inline ModeStatus *modeStatus() {
    return reinterpret_cast<ModeStatus *>(reinterpret_cast<char *>(gt2k_game::getGameStatus()) + 0x307c8);
}

static inline gt2k_game::SoundConfig *soundConfig() {
    return &gt2k_game::getGameStatus()->soundConfig;
}

LinkOrganization *createLinkOrganization(LinkBattleInfo *) __asm__("createOrganization__C15RaceInfoBuilder");

} // namespace gt2k_menu

using namespace gt2k_menu;

static inline void playOpening() {
    OpeningMovie movie("stream/opening.pss");
    playMenuMovie(&movie);
}

static inline void resumeChampionship() {
    if (*savedChampionship())
        launchArcadeChampionship(reinterpret_cast<void *>(1));
}

// Applies the language in a loaded save, then resumes the championship it holds, if any.
static inline void resumeSavedGame() {
    applyLanguageSelection(savedLanguage());
    resumeChampionship();
}

static inline int runLoadDialog(int dialog) {
    return runRecordDialog(dialog, 0, 0, 0, 0, 0, 0, 0, 0);
}

static inline void manageRecords(int dialog) {
    void *heap = pdistd::memalign(64, 0xd00000);
    runRecordDialog(dialog, 0, 0, 0, heap, 0xd00000, 0, 0, 0);
    pdistd::free(heap);
}

int main(int argc, char **argv) {
    startRaceModules(argc, argv);
#if GT3_MULTI_LANGUAGE_BOOT
    // Europe takes its language from a save before showing any text; without one it asks.
    int language = readSavedLanguage();
    if (language != -1) {
        setLanguage(&languageInfo, language);
        launchMcWarning();
        playOpening();
        if (runLoadDialog(27))
            resumeSavedGame();
        else
            runLanguageMenu();
    } else {
        runLanguageMenu();
        launchMcWarning();
        playOpening();
        if (runLoadDialog(27))
            resumeSavedGame();
    }
#else
    launchMcWarning();
    playOpening();
#if GT3_SAVED_GAME_RESUME
    if (runLoadDialog(27))
        resumeSavedGame();
#else
    // Japan keeps no language in the save and checks for a championship even when nothing was loaded.
    runLoadDialog(27);
    resumeChampionship();
#endif
#endif
    for (;;) {
        if (!runGtModeMenu()) {
            // An idle menu shows five demos, then the opening movie again.
            if (!launchNextDemo() && !launchNextDemo() && !launchNextDemo() && !launchNextDemo() &&
                !launchNextDemo())
                playOpening();
            continue;
        }
        setPageMode(2);
        switch (session()->mode) {
        case 0: break;
        case 1: launchArcade(); break;
        case 2: launchArcadeChampionship(0); break;
        case 3: launchArcadeSingle(); break;
        case 4: launchArcadeAlternate(); break;
        case 5: launchSelectedDemo(); break;
        case 6: launchLicenseTest(); break;
        case 7: launchMachineTest(); break;
        case 8: launchGtMode(); break;
        case 11: runReplayTheater(0); break;
        case 12: runReplayTheater(1); break;
        case 13: runSavedLogger(); break;
        case 26:
#if GT3_SAVED_GAME_RESUME
            if (runLoadDialog(26))
                resumeSavedGame();
#else
            runLoadDialog(26);
            resumeChampionship();
#endif
            break;
        case 25: manageRecords(25); break;
        case 24: manageRecords(24); break;
        case 9: runOptionMenu(); break;
        }
    }
}

namespace gt2k_menu {

void launchArcadeChampionship(void *args) {
    getRaceState()->mode = 2;
    runArcadeChampionship(args);
}

void launchArcadeSingle() {
    getRaceState()->mode = 2;
    runArcadeRace();
}

void launchArcadeAlternate() {
    getRaceState()->mode = 2;
    runArcadeRace();
}

void launchSelectedDemo() {
    const char *name = reinterpret_cast<char *>(gt2k_game::getGameStatus()) + 0x3080c;
    {
        RaceDataBase db;
        db.select(carDatabaseKey(name));
    }
    allocateRaceSubsystems(reinterpret_cast<void *>(0x20000), 2);
    DemoRaceInfo info;
    selectRaceInfo(&info, carDatabaseKey(name));
    info.option = 0;
    DemoOrganization *organization = createDemoOrganization(&info);
    organization->demo = 1;
    DemoRace race;
    race.organization = organization;
    race.run();
    if (organization) organization->destroy();
    releaseRaceSubsystems();
}

void launchLicenseTest() {
    getRaceState()->mode = 4;
    runLicenseTest();
}

void launchMachineTest() {
    getRaceState()->mode = 5;
    runMachineTest();
}

void launchGtMode() {
    getRaceState()->mode = 7;
    void *car = savedGarageSelectedCar__FUi(gt2k_game::getGameStatus());
    updateRiddenCar__FP12TuningGarageUx(gt2k_game::getGameStatus(), car);
    GtModeLaunchArgs args;
    args.field00 = 0;
    args.field04 = 0;
    args.field08 = 0;
    args.field0c = 0;
    args.field10 = 0;
    args.field14 = 0;
    args.field18 = 0;
    args.field1c = 0;
    args.field20 = 0;
    args.field24 = 0;
    args.field28 = 0;
    args.field2c = 0;
    args.field30 = 0;
    args.field34 = 0;
    args.field38 = 0;
    int toggle = getGameOptions()->freeRunToggle ^ 1;
    void *f84 = getRaceState()->field84;
    void *f44 = getRaceState()->field44;
    args.field18 = toggle;
    args.field04 = f84;
    args.field08 = f44;
    args.field24 = 3;
    args.field00 = 0;
    args.field10 = 0;
    args.field14 = 0;
    args.field1c = 0;
    runGtModeEvent(&args, 1);
}

} // namespace gt2k_menu

struct ReplayOrganization {
    unsigned char state[2240];
    const VirtualSlot *vtable;
    void destroy() {
        const VirtualSlot &slot = vtable[1];
        reinterpret_cast<void (*)(void *, int)>(slot.function)(
            reinterpret_cast<char *>(this) + slot.adjust, 3);
    }
};

// A whole replay file, on the 64-byte boundary a card read needs.
struct ReplayTheaterBuffer {
    unsigned char data[REPLAY_DATA_SIZE + 64];
    ReplayRaceHeader *aligned() {
        return reinterpret_cast<ReplayRaceHeader *>((reinterpret_cast<int>(data) + 63) & ~63);
    }
};

// Loads a replay from the memory card and plays it as the race mode that recorded it.
// The dialog fills the buffer passed in place of its race code.
void runReplayTheater(int direct) {
    gameAudio::stopPlayback();
    allocateRaceSubsystems(reinterpret_cast<void *>(0x20000), 2);
    ReplayTheaterBuffer buffer;
    ReplayRaceHeader *header = buffer.aligned();
    if (gt2k_menu::runRecordDialog(direct ? gt2k_menu::RECORD_DIALOG_PLAY_REPLAY
                                          : gt2k_menu::RECORD_DIALOG_LOAD_REPLAY, 0, 0,
                                   reinterpret_cast<gt2k_menu::RaceRecordCode *>(header),
                                   0, 0, 0, 0, 0)) {
        int size = (static_cast<int>(RaceModeRegistration::maximumSize) + 63) & ~63;
        void *raceMemory = __builtin_alloca(size);
        RaceReplayInformation info(header);
        ReplayOrganization *organization = reinterpret_cast<ReplayOrganization *>(info.createOrganization());
        RacePS2Base *race = reinterpret_cast<RacePS2Base *>(info.createRace(raceMemory, size));
        // A solitaire replay that carries ghost records opens through the solitaire loader.
        if (hasGhostRecordData(reinterpret_cast<unsigned int>(header) + REPLAY_HEADER_SIZE) == 1 &&
            dynamic_cast<RaceSolitaire *>(race) != 0) {
            static_cast<RaceSolitaire *>(race)->openReplay(0, header);
        } else {
            race->loadReplay(header);
        }
        race->organization = organization;
        // Japan v1.01 takes one argument in RacePS2Base::v42; NA and EU added a second flag.
#if !GT3_RACE_RETRY_PARAMETER
        race->v42(1);
#else
        race->v42(1, 1);
#endif
        destroyReplayRace(&info, race, 0);
        if (organization) organization->destroy();
    }
    gt2k_menu::releaseRaceSubsystems();
}

namespace gt2k_menu {

static int demoIndex = -1;

int launchNextDemo() {
    allocateRaceSubsystems(reinterpret_cast<void *>(0x20000), 2);
    int count = courseCatalogDemoCount(demoDatabase());
    int required;
    do {
        if (++demoIndex >= count) demoIndex -= count;
        required = courseCatalogDemoRequired(demoDatabase(), demoIndex);
    } while (savedGarageHasSuperLicense(reinterpret_cast<unsigned>(gt2k_game::getGameStatus())) < required);
    int index = demoIndex;
    unsigned long course = carDatabaseKey(courseCatalogDemoCourse(demoDatabase(), index));
    {
        RaceDataBase db;
        int type = raceCategoryType(db.view(), course);
        for (int i = 0; i < count; ++i) {
            db.select(carDatabaseKey(courseCatalogDemoEvent(demoDatabase(), index)));
            if (type == raceCategoryType(db.view(), db.categoryId())) break;
            if (++index >= count) index = 0;
        }
    }
    unsigned long event = carDatabaseKey(courseCatalogDemoEvent(demoDatabase(), index));
    DemoRaceInfo info;
    const char *car = courseCatalogDemoCar(demoDatabase(), index);
    if (car) info.car = carDatabaseKey(car);
    info.position = courseCatalogDemoPosition(demoDatabase(), index);
    info.option = courseCatalogDemoOption(demoDatabase());
    selectRaceInfo(&info, event);
    if (index == count - 1) course = setRaceSelectionSlot(reinterpret_cast<unsigned>(&info));
    select__18SinglePlayerCourseUl(&info, course);
    selectRaceInfo(&info, event);
    DemoOrganization *organization = createDemoOrganization(&info);
    DemoRace race;
    race.organization = organization;
    race.run();
    int result = race.outcome();
    if (organization) organization->destroy();
    releaseRaceSubsystems();
    if (result == 5) return 0;
    return 1;
}

void launchArcade() {
    enum { Exit, Menu, SingleRace, TimeTrial, FreeRun, SplitBattle, LinkBattle };
    ArcadeArgs args;
    int state = Menu;
    int quit = 0;
    do {
        switch (state) {
        case Exit:
            quit = 1;
            break;
        case Menu:
            args.clear();
            if (!runArcadeSessions(&args)) {
                state = Exit;
            } else {
                switch (args.type) {
                case 0: break;
                case 1: state = SingleRace; break;
                case 2: state = TimeTrial; break;
                case 3: state = FreeRun; break;
                case 4: state = SplitBattle; break;
                case 5: state = LinkBattle; break;
                }
            }
            break;
        case SingleRace:
            modeStatus()->mode = 6;
            runArcadeRace(&args);
            state = Menu;
            break;
        case FreeRun:
            modeStatus()->mode = 7;
            runGtModeEvent(&args, 0);
            state = Menu;
            break;
        case TimeTrial:
            modeStatus()->mode = 0;
            runTimeTrial(&args);
            state = Menu;
            break;
        case SplitBattle:
            modeStatus()->mode = 1;
            runSplitBattle(&args);
            state = Menu;
            break;
        case LinkBattle:
            modeStatus()->mode = 3;
            allocateRaceSubsystems(reinterpret_cast<void *>(0x20000), 8);
            {
                LinkBattleInfo info;
                raceInfoSetWord48(reinterpret_cast<unsigned int>(&info), linkedPortCount());
                const char *course = reinterpret_cast<const char *>(args.course);
                selectRaceInfo(&info, carDatabaseKey("AEAT0001"));
                for (int i = 0; i < 8; ++i) {
                    PortFlags *flags = mappedPortFlags(i);
                    if (flags) {
                        const char *category = arcadeClassName(flags->index);
                        const char *car = reinterpret_cast<const char *>(
                            reinterpret_cast<GroupedRecords *>(getCourseDatabase())->wideKey(
                                flags->active, reinterpret_cast<int>(category)));
                        pdistd::printf("%d:%d:%s\n", flags->active, flags->index, car);
                        unsigned long id = carDatabaseKey(car);
                        info.selectCar(id, i);
                        info.setColorIndex(i, flags->mode);
                        info.setFirstOption(i, flags->pending != 0);
                        info.setSecondOption(i, flags->state != 0);
                        if (i == localPortIndex())
                            info.setThirdOption(i, soundConfig()->raceOptions[0]);
                        else
                            info.setThirdOption(i, 0);
                    }
                }
                LinkOrganization *organization = createLinkOrganization(&info);
                raceOrgSelectCourse(reinterpret_cast<RaceOrganization *>(organization), carDatabaseKey(course));
                organization->countdown = 10;
                {
                    LinkBattleRace race;
                    race.organization = organization;
                    race.run();
                    delete organization;
                }
                releaseRaceSubsystems();
                state = Menu;
            }
            break;
        }
    } while (!quit);
    setPageMode(2);
}

} // namespace gt2k_menu

template void RaceBattleInformationT<8>::selectCar(unsigned long id, int player);
