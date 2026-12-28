#ifndef GT3_CORE_MENU_RACE_LAUNCH_H
#define GT3_CORE_MENU_RACE_LAUNCH_H

#include "core/menu/menu_session.h"
#include "gt3/edition.h"
#include "gt3/edition_manifest.h"
#include "core/menu/shortmenu_state.h"
#include "core/race/driver_options.h"
#include "core/race/link_battle_info.h"
#include "core/race/race_database.h"
#include "game/RacePS2Base.h"

struct EntryParts;
struct RaceEntryList;

/* The odometer a car carries between the garage and a race. */
struct RaceRecordHolder {
    unsigned char car[0x204];
    int block[8];

    void storeToEntry(RaceEntryList *list, int index) const;
    int loadFromEntry(RaceEntryList *list, int index);
};

struct RaceListOwner {
    int findIndex(int key) const;
};

/* The parts of a race's rules that decide what the menus show and award. */
struct RaceRules {
    unsigned char rulesHeader[409];
    unsigned char laps;
    unsigned char lapsTail[467 - 410];
    unsigned char prizeCategory;
    unsigned char prizeTail[482 - 468];
    unsigned short seriesPrize;
};

const char *raceCategoryPrefix(int category);
int raceCategoryType(RaceDatabaseView *view, unsigned long key);
int getRacePrizeMoney(RaceDatabaseView *view, int place);
unsigned long raceInformationResolvedId(void *info);
unsigned int raceOrgSetEntryAutomatic(unsigned int organization, unsigned int option, unsigned int index);
unsigned int carBestLapTime(unsigned int car);
void allocateRaceSubsystems(void *size, int cars);
void raceOrgCopyCarEquipment(RaceOrganization *organization, int index, const CarEquipmentState *equipment);
void resetRecordActivity(RaceOrganization *organization, int index) __asm__("resetRecordActivity__16RaceOrganizationi");
extern "C" void selectRaceInfo(void *info, unsigned long race);
extern "C" void copyRaceOptions(int *settings);

namespace gt2k_race {
struct GridRace;
struct RaceResultContext;
struct RaceResultTable;
void rankByPower(GridRace *race);
void rankByTime(GridRace *race);
void buildRaceResults(RaceResultContext *race, RaceResultTable *results, int checkFinish);
void buildGridResults(RaceResultContext *race, RaceResultTable *results, int byPower);
void selectRaceByCode(const char *code);
}

struct LoggedOrganization;

namespace gt2k_menu {

int launchRecords(void *arg);
int runRaceLogger(LoggedOrganization *organization, int useReplayedCar);
int runOptionMenu();
int runSettingMenu(unsigned long courseKey, void *race);
void releaseRaceSubsystems();
void showRaceRecord(int mode, unsigned long courseKey, unsigned long carKey, void *raceCode, void *race);
void improveCourseRank(int rank, int course);
int launchRacePrize(int money, int place, int category, int consolation);
int playUnlockedEndingMovies(const char *race, int place);

// What a short menu returns for the item that closed it.
enum RaceMenuChoice {
    RACE_MENU_EXIT = 1,
    RACE_MENU_REPLAY = 2,
    RACE_MENU_RESTART = 3,
    RACE_MENU_SETTING = 4,
    RACE_MENU_PRACTICE = 5,
    RACE_MENU_START = 6,
    RACE_MENU_NEXT_ROUND = 7,
    RACE_MENU_OPTION = 8,
    RACE_MENU_SAVE_REPLAY = 9,
    RACE_MENU_LOAD_GHOST = 10,
    RACE_MENU_SAVE_GHOST = 11,
    RACE_MENU_LOGGER = 14,
    RACE_MENU_DEMO = 15,
    RACE_MENU_SAVE_GAME = 16,
    RACE_MENU_RECORDS = 17
};

// The menu shown around each kind of race.
enum RaceMenuPage {
    RACE_MENU_PAGE_EVENT,
    RACE_MENU_PAGE_EVENT_RESULT,
    RACE_MENU_PAGE_SERIES,
    RACE_MENU_PAGE_SERIES_RESULT,
    RACE_MENU_PAGE_400M,
    RACE_MENU_PAGE_1000M,
    RACE_MENU_PAGE_TOP_SPEED,
    RACE_MENU_PAGE_LICENSE,
    RACE_MENU_PAGE_COUNT
};

extern ShortmenuDefinition raceMenus[RACE_MENU_PAGE_COUNT];

struct LaunchCar {
    unsigned char state[0x1464];
    unsigned char finished;
    unsigned char stateTail[5804 - 0x1465];
    float topSpeed;
};

struct LaunchEntry {
    unsigned char links[24];
    LaunchCar *car;
    unsigned char race[0x20e4 - 28];
    bool automatic;
    unsigned char state[0x20fc - 0x20e8];
    int points;
};

struct LaunchEntries {
    int count;
    int capacity;
    LaunchEntry **entries;
    RaceEntryBase *base() { return reinterpret_cast<RaceEntryBase *>(this); }
    LaunchEntry *player() const { return entries[0]; }
};

/* The race the menus prepare, and the results it leaves for them. */
struct LaunchOrganization {
    int settings[6];
    LaunchEntries *entries;
    unsigned char entriesTail[12];
    RaceDatabaseView *event;
    unsigned char eventTail[64 - 44];
    struct Finish {
        int ghost, demo;
        bool record, best;
        bool isRecord() const { return record; }
        bool isBest() const { return best; }
    } finish;
    unsigned char finishTail[108 - 80];
    bool menuActive;
    unsigned char menuTail[128 - 112];
    bool demoActive;
    unsigned char raceData[2240 - 132];
    virtual ~LaunchOrganization();

    const RaceRules *rules() const { return reinterpret_cast<const RaceRules *>(event->race); }
    int categoryType() const { return raceCategoryType(event, event->categoryId); }
    RaceEntryList *list() { return reinterpret_cast<RaceEntryList *>(this); }
    RaceOrganization *organization() { return reinterpret_cast<RaceOrganization *>(this); }
    gt2k_race::GridRace *grid() { return reinterpret_cast<gt2k_race::GridRace *>(this); }
    gt2k_race::RaceResultContext *context() { return reinterpret_cast<gt2k_race::RaceResultContext *>(this); }
    unsigned int handle() { return reinterpret_cast<unsigned int>(this); }
    int findIndex(int key) const { return reinterpret_cast<const RaceListOwner *>(this)->findIndex(key); }
};

// Keeps the ghost of the run just driven.
void onGhostRecord(LaunchOrganization *organization, int mode, int shareActivity) __asm__("onGhostRecord__11RaceFreeRunii");
extern "C" void refreshRacePageModel(LaunchOrganization *organization);

LaunchOrganization *createLaunchOrganization(void *info) __asm__("createOrganization__C15RaceInfoBuilder");

/* Totals of the races driven, at the head of the game status. */
struct RaceTally {
    unsigned char tallyHeader[12];
    int started;
    int finished;
    int won;
    unsigned char moneyBlock[16];
    int distance;
};

static inline RaceTally *raceTally() {
    return reinterpret_cast<RaceTally *>(gt2k_game::getGameStatus());
}

static inline gt2k_game::SoundConfig *options() {
    return &gt2k_game::getGameStatus()->soundConfig;
}

static inline int automaticShift() {
    return options()->raceOptions[4] ^ 1;
}

static inline gt2k_race::RaceResultTable *resultTable(ShortMenuTextState *text) {
    return reinterpret_cast<gt2k_race::RaceResultTable *>(text);
}

/* The one-player race the rules of an event describe. */
#define GT3_SINGLE_RACE_INFO_BODY \
    int thirdOption; \
    int automatic; \
    BattleDriverCar car; \
    void setThirdOption(int value) { thirdOption = value; } \
    void setAutomatic(int value) { automatic = value; } \
    const RaceRules *rules() const { \
        return reinterpret_cast<const RaceRules *>(reinterpret_cast<const RaceDatabaseView *>(this)->race); \
    }

struct SingleRaceInfo {
    RaceInformation base;
    GT3_SINGLE_RACE_INFO_BODY
};

struct GTModeRaceInfo : RaceInformation {
    GT3_SINGLE_RACE_INFO_BODY
    GTModeRaceInfo() __asm__("__10GTModeInfo");
    virtual ~GTModeRaceInfo();
    void setCar(const EntryCarSpec *spec) __asm__("copyRaceCourseEntryEquipment__FUiUl");
};

struct MachineTestRaceInfo : RaceInformation {
    GT3_SINGLE_RACE_INFO_BODY
    MachineTestRaceInfo() __asm__("__15MachineTestInfo");
    virtual ~MachineTestRaceInfo();
    void setCar(const EntryCarSpec *spec) __asm__("setCar__26RaceMachineTestInformationPC17CarEquipmentState");
    // Holding the pointer by reference keeps the caller's car in memory between uses.
    void setSessionCar(SessionCar *const &car) { setCar(car->entry()); }
};

struct MachineTestRace {
    void *dispatch;
    LaunchOrganization *organization;
    char raceState[GT3_SELECT_EDITION(0x48a80, 0x3fa40, 0x48e80) - 8];
    MachineTestRace(int test) __asm__("__15RaceMachineTesti");
    ~MachineTestRace();
};

/* One license test, with the state a paused demo hides behind its menu. */
struct LicenseTestRace {
    void *dispatch;
    LaunchOrganization *organization;
    char raceState[GT3_SOLITAIRE_STATUS_OFFSET - 8];
    int status;
    char licenseState[GT3_LICENSE_MODE_SIZE - GT3_SOLITAIRE_STATUS_OFFSET - 4];
    LicenseTestRace() __asm__("__11RaceLicense");
    ~LicenseTestRace();
    int getStatus() const { return status; }
    void setStatus(int value) { status = value; }
};

// A race object held by value replays through its own type; Japan's runner takes no fade.
#if !GT3_RACE_RETRY_PARAMETER
#define RUN_DEMO_RACE(race, mode) runDemoRace(race, mode)
#else
#define RUN_DEMO_RACE(race, mode) runRaceWithRetry(race, mode, 1)
#endif

struct ArcadeRace : RacePS2Base {
#if !GT3_LARGE_DIAL_BUFFERS
    char raceState[0x31580 - sizeof(RacePS2Base)];
#else
    char raceState[0x34580 - sizeof(RacePS2Base)];
#endif
    ArcadeRace() __asm__("__10RaceArcade");
    virtual ~ArcadeRace();
    void run(int mode) {
#if !GT3_RACE_RETRY_PARAMETER
        v42(mode);
#else
        v42(mode, 1);
#endif
    }
};

struct ChampionshipRace : RacePS2Base {
#if !GT3_LARGE_DIAL_BUFFERS
    char raceState[0x31600 - sizeof(RacePS2Base)];
#else
    char raceState[0x34600 - sizeof(RacePS2Base)];
#endif
    ChampionshipRace() __asm__("__16RaceChampionship");
    virtual ~ChampionshipRace();
    void run(int mode) {
#if !GT3_RACE_RETRY_PARAMETER
        v42(mode);
#else
        v42(mode, 1);
#endif
    }
};

struct PracticeRace {
    void *dispatch;
    LaunchOrganization *organization;
#if !GT3_LARGE_DIAL_BUFFERS
    char raceState[0x30c40 - 8];
#else
    char raceState[0x33c40 - 8];
#endif
    PracticeRace() __asm__("__16RaceFreePractice");
    ~PracticeRace();
    void run(int mode) {
        RUN_DEMO_RACE(this, mode);
    }
};

} // namespace gt2k_menu

#endif
