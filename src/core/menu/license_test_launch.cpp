#define GT3_EMIT_RECORDS_MENU_ARG_RTTI
#define GT3_EMIT_GARAGE_CAR_VTABLES
#include <new>
#include <string.h>
#include "core/garage/garage_car_base_info.h"
#include "core/garage/garage_car_cell.h"
#include "core/garage/race_category.h"
#include "core/menu/object_layouts.h"
#include "core/menu/plist.h"
#include "core/menu/race_launch.h"
#include "core/menu/race_record_dialog.h"
#include "core/race/championship_progress.h"
#include "core/records/machine_test_results.h"
#include "gt3/edition.h"
#include "core/menu/operator_base.h"
#include "core/garage/garage_car.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#include "core/menu/records_menu_arg.h"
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
#include "core/race/retry_pause.h"
#include "core/hud/examination_displayer_types.h"
#include "core/race/license_pause_type.h"
#include "core/menu/smart_index_double_range.h"
#include "core/menu/shortmenu_control_type.h"
#include "core/system/rtti_runtime.h"

struct PresetCatalog;
struct RaceSolitaire;
char *copyLowercase(char *dst, const char *src);
int equipmentHiddenByRegion(const void *car);
void parseRaceCode(const char *name, RaceCategory *category, int *index);
void setupMachineTest(void *race, int mode);
void finalizeMachineTestRace(void *race) __asm__("finalizeMachineTestRace__FP15RaceMachineTest");
void resumeChampionship(ChampionshipProgress *progress);
int checkChampionshipStanding(void *progress);
void resetChampionshipProgress(ChampionshipProgress *progress) __asm__("resetChampionshipProgress__Fv");
unsigned long usesHundredfoldCredits(ChampionshipProgress *progress) __asm__("usesHundredfoldCredits__Fv");

// The same language test, which Europe records under its own address.
#if GT3_MULTI_LANGUAGE_BOOT
unsigned long usesEuropeanLanguage(void *info) __asm__("usesBritishLanguageEu__FPCv");
#else
unsigned long usesEuropeanLanguage(void *info) __asm__("usesBritishLanguage__Fv");
#endif
unsigned int racePresetCarColor(unsigned int info, unsigned int index);

// Destructors take an implicit mode parameter on both normal and unwind paths;
// alias them to the existing free-function ABI names.
__asm__("__9GarageCar = __14SessionCarCell");
__asm__("_$_Q29gt2k_menu15LicenseRaceInfo = destroyMachineTestInfo__FP14RaceInfoHeaderi");
__asm__("_$_Q29gt2k_menu15LicenseTestRace = destroy__16RaceLicenseStatei");
__asm__("_$_Q29gt2k_menu14LicenseTestCar = destroyCarEquipments");
__asm__("_$_Q29gt2k_menu19MachineTestRaceInfo = destroyMachineTestInfo__FP14RaceInfoHeaderi");
__asm__("_$_Q29gt2k_menu15MachineTestRace = destroyMachineTestMode__FPvi");
__asm__("_$_Q29gt2k_menu14GTModeRaceInfo = destroyGTModeInfo__FP14RaceInfoHeaderi");
__asm__("_$_Q29gt2k_menu12PracticeRace = race_free_practice_dtor__FPvi");
__asm__("_$_Q29gt2k_menu10SeriesInfo = destroyChampionshipInfo__FP14RaceInfoHeaderi");

extern "C" {
int loadCatalogPreset(PresetCatalog *catalog, int index, EntryCarSpec *car);
void destroyCellValue(void *car, int flags) __asm__("_$_14CarInformation");
void destroyPCell(void *cell, int flags) __asm__("_$_Q29gt2k_menu5pCell");
extern char garageCarInfoVt[] __asm__("_vt$9GarageCar$14CarInformation");
extern char garageCarVt[] __asm__("_vt$9GarageCar");
extern char garageCarCellVt[] __asm__("_vt$Q29gt2k_menut4Cell1Z9GarageCar");
}

struct SplitTimerState {
    unsigned long long elapsed;
    int flags;
    int limit;
    int extra;

    void reset();
};

namespace gt2k_race {

struct LicenseFinish;
struct ChampionshipProgress;
int recordLicenseFinish(LicenseFinish *finish, const char *name, int *category, int *flags);
int loadDemoReplay(RaceSolitaire *race, const char *name);
void buildSeriesResults(RaceResultContext *race, RaceResultTable *results, ChampionshipProgress *series);

} // namespace gt2k_race

namespace gt2k_menu {

int runLicenseShortMenu(ShortmenuDefinition *menu, ShortMenuTextState *text, int target, void *arg,
                        const char *param, int single);
int launchLicenseGet(int license);
int launchTrophyGet(int prize, int trophy);

inline RecordsMenuArgMachinetest::RecordsMenuArgMachinetest() {}
inline RecordsMenuArg_0_400::RecordsMenuArg_0_400() {}
inline RecordsMenuArg_0_1000::RecordsMenuArg_0_1000() {}
inline RecordsMenuArgMaxSpeed::RecordsMenuArgMaxSpeed() {}
inline RecordsMenuArgLicense::RecordsMenuArgLicense(int category, int testIndex)
    : m_category(category), m_testIndex(testIndex) {}

const unsigned int NO_LAP_TIME = 359999999;

// A passcode carries the result in 22 bits.
const unsigned int MAX_ENCODED_TIME = 0x3fffff;
const int LICENSE_TEST_CODE = 2;
const int LICENSE_GET_FLAG = 1;

ShortmenuDefinition raceMenus[RACE_MENU_PAGE_COUNT] = {
    { "menu/qm_gt_event.mbl", "root", 21 },
    { "menu/qm_gt_result.mbl", "root", 22 },
    { "menu/qm_gt_event_champ.mbl", "root", 21 },
    { "menu/qm_gt_result_champ.mbl", "root", 22 },
    { "menu/qm_gt_mt_400.mbl", "root", 21 },
    { "menu/qm_gt_mt_1000.mbl", "root", 21 },
    { "menu/qm_gt_mt_max.mbl", "root", 21 },
    { "menu/qm_gt_license.mbl", "root", 21 }
};

/* The eight tests of one license, in the order the records keep them. */
enum LicenseTest {
    LICENSE_TEST_1,
    LICENSE_TEST_2,
    LICENSE_TEST_3,
    LICENSE_TEST_4,
    LICENSE_TEST_5,
    LICENSE_TEST_6,
    LICENSE_TEST_7,
    LICENSE_TEST_8
};

struct LicenseTestCar : EntryCarSpec {
    LicenseTestCar() __asm__("constructCarEquipments");
    ~LicenseTestCar();
};

/* The race information of a license test, which picks the car to be driven. A car
   hidden in the player's region gives way to a second one, except in Japan. */
struct LicenseRaceInfo : RaceInformation {
    GT3_SINGLE_RACE_INFO_BODY
    LicenseRaceInfo() __asm__("__15MachineTestInfo");
    virtual ~LicenseRaceInfo();
    void setCar(const EntryCarSpec *spec) __asm__("setCar__26RaceMachineTestInformationPC17CarEquipmentState");
    PresetCatalog *catalog() { return reinterpret_cast<PresetCatalog *>(this); }
    void loadPreset(EntryCarSpec *car) {
        int index = 0;
        loadCatalogPreset(catalog(), 0, car);
#if GT3_REGION_HIDDEN_CARS
        if (usesEuropeanLanguage(this) && equipmentHiddenByRegion(car)) {
            index = 1;
            loadCatalogPreset(catalog(), 1, car);
        }
#endif
        unsigned long color = racePresetCarColor(reinterpret_cast<unsigned int>(this), index);
        if (color != 0xffffffffUL) car->setColorId(color);
    }
};

/* The championship being driven: the rules of its current race and the standings so far. */
struct SeriesInfo : ChampionshipProgress {
    SeriesInfo() __asm__("__16ChampionshipInfo");
    ~SeriesInfo();
    void setCar(const EntryCarSpec *spec) __asm__("setChampionshipEntryCar__FUiUl");
    SingleRaceInfo *race() { return reinterpret_cast<SingleRaceInfo *>(this); }
    // The flag to raise once the last round is driven, and nothing before that.
    int whenOver(int flag) const {
        return current >= limit ? flag : 0;
    }
    void saveRoster() const __asm__("restore__C18ReplayRosterRecord");
    int pointsOf(int index) const __asm__("championshipPointsOf__FUiUi");
    gt2k_race::ChampionshipProgress *results() { return reinterpret_cast<gt2k_race::ChampionshipProgress *>(this); }
    void keepGrid() { hasGrid = 1; }
};

int loadCarFlags(void *equipment, unsigned long id) __asm__("load__19CarInformationFlagsUl");

static inline LicenseRecords *licenses() {
    return &gt2k_game::getGameStatus()->licenseRecords;
}

} // namespace gt2k_menu

namespace gt2k_game {

// Enters a machine test result in its ranking, asking the driver for a name when it places,
// and stores the passcode that proves it. Speeds are encoded in thousandths.
void recordMachineTest(int mode, unsigned int time, const MachineTestCar *car,
                       unsigned long category, float speed) {
    char name[64];
    RecordDriverName encoded;
    int rank;
    MachineTestRecordSet *records = machineTestRecords();
    // A passcode carries the result in 22 bits.
    const unsigned int maxResult = 0x3fffff;
    switch (mode) {
    case MACHINE_TEST_MAX_SPEED:
        time = (unsigned int)(speed * 1000.0f);
        if (time == 0 || time > maxResult) return;
        rank = records->insertMaxSpeed(MACHINE_TEST_MAX_SPEED, speed);
        if (rank < 0) return;
        gt2k_menu::runNameEntry(name);
        records->insertCarCode(MACHINE_TEST_MAX_SPEED, name, rank);
        records->insertCarId(MACHINE_TEST_MAX_SPEED, car->carId, rank);
        encodeTestRecord(encoded.name, time, car, category, MACHINE_TEST_CODE_MAX_SPEED, name);
        records->insertDriverName(MACHINE_TEST_MAX_SPEED, encoded.name, rank);
        break;
    case MACHINE_TEST_0_1000:
        if (time > maxResult) return;
        rank = records->insertTime(MACHINE_TEST_0_1000, time);
        if (rank < 0) return;
        gt2k_menu::runNameEntry(name);
        records->insertCarCode(MACHINE_TEST_0_1000, name, rank);
        records->insertCarId(MACHINE_TEST_0_1000, car->carId, rank);
        encodeTestRecord(encoded.name, time, car, category, MACHINE_TEST_CODE_0_1000, name);
        records->insertDriverName(MACHINE_TEST_0_1000, encoded.name, rank);
        break;
    case MACHINE_TEST_0_400:
        if (time > maxResult) return;
        rank = records->insertTime(MACHINE_TEST_0_400, time);
        if (rank < 0) return;
        gt2k_menu::runNameEntry(name);
        records->insertCarCode(MACHINE_TEST_0_400, name, rank);
        records->insertCarId(MACHINE_TEST_0_400, car->carId, rank);
        encodeTestRecord(encoded.name, time, car, category, MACHINE_TEST_CODE_0_400, name);
        records->insertDriverName(MACHINE_TEST_0_400, encoded.name, rank);
        break;
    }
}

} // namespace gt2k_game

namespace gt2k_menu {

// Runs a machine test over 400 m, 1000 m or for top speed: its menu, the run and
// the records it may set, until the player leaves.
int runMachineTest() {
    allocateRaceSubsystems(reinterpret_cast<void *>(0x20000), 2);
    {
        const char *raceName = session()->raceName;
        SessionCar *car = session()->battleCars[0];
        gt2k_race::selectRaceByCode(raceName);
        MachineTestRaceInfo info;
        info.setSessionCar(car);
        info.setAutomatic(automaticShift());
        info.setThirdOption(options()->raceOptions[0]);
        selectRaceInfo(&info, carDatabaseKey(raceName));
        LaunchOrganization *organization = createLaunchOrganization(&info);
        int test = gt2k_game::MACHINE_TEST_MAX_SPEED;
        ShortmenuDefinition menu;
        menu = raceMenus[RACE_MENU_PAGE_TOP_SPEED];
        if (!strcmp(raceName, "M1000")) {
            menu = raceMenus[RACE_MENU_PAGE_1000M];
            test = gt2k_game::MACHINE_TEST_0_1000;
        }
        if (!strcmp(raceName, "M400")) {
            menu = raceMenus[RACE_MENU_PAGE_400M];
            test = gt2k_game::MACHINE_TEST_0_400;
        }
        MachineTestRace race(test);
        race.organization = organization;
        unsigned long carKey = car->spec.id;
        unsigned long courseKey = raceInformationResolvedId(&info);
        ShortMenuTextState text;
        text.setPage(&info);
        int distance = 0;
        int running = 1;
        const char *dialog = 0;
        LaunchOrganization::Finish finish;
        do {
            {
                LapTimeState record;
                MachineTestRecordSet *records = gt2k_game::machineTestRecords();
                if (test == gt2k_game::MACHINE_TEST_MAX_SPEED) {
                    text.setTopSpeed(records->getMaxSpeed(gt2k_game::MACHINE_TEST_MAX_SPEED, 0));
                    for (int i = 0; i < 3; ++i) {
                        reinterpret_cast<float &>(record.field0c) =
                            records->getMaxSpeed(gt2k_game::MACHINE_TEST_MAX_SPEED, i);
                        record.field04 = reinterpret_cast<int>(
                            records->getCarCode(gt2k_game::MACHINE_TEST_MAX_SPEED, i));
                        text.setLap(i, record);
                    }
                } else {
                    text.setTotalTime(records->getTime(test, 0));
                    for (int i = 0; i < 3; ++i) {
                        record.maxTimeMs = records->getTime(test, i);
                        record.field04 = reinterpret_cast<int>(records->getCarCode(test, i));
                        text.setLap(i, record);
                    }
                }
            }
            organization->menuActive = true;
            setupMachineTest(&race, 2);
            int choice = runShortMenu(&menu, &text, reinterpret_cast<int>(&race), 0, dialog);
            dialog = 0;
            if (text.isGhostRecorded() && text.isGhostKept()) {
                onGhostRecord(organization, 0, 0);
                text.setGhostRecorded(false);
                text.setGhostKept(false);
            }
            finalizeMachineTestRace(&race);
            organization->menuActive = false;
            switch (choice) {
            case RACE_MENU_START: {
                copyRaceOptions(organization->settings);
                setDriverTireGrade(organization->handle(), options()->raceOptions[10], 0);
                raceOrgSetEntryAutomatic(organization->handle(), options()->raceOptions[0], 0);
                setDriverAutomatic(organization->handle(), automaticShift(), 0);
                reinterpret_cast<RaceRecordHolder *>(car)->storeToEntry(organization->list(), 0);
                RUN_DEMO_RACE(&race, 0);
                distance += reinterpret_cast<RaceRecordHolder *>(car)->loadFromEntry(organization->list(), 0);
                organization->entries->base()->sortByRank();
                finish = organization->finish;
                text.enableReplay();
                if (finish.isRecord()) {
                    text.setGhostRecorded(true);
                    if (options()->raceOptions[5]) {
                        text.setGhostKept(true);
                        dialog = 0;
                    } else {
                        text.setGhostKept(false);
                        dialog = "ghost_dlg";
                    }
                }
                if (finish.isBest()) {
                    refreshRacePageModel(organization);
                    text.enableLogger();
                    text.enableGhost();
                }
                LaunchCar *driven = organization->entries->player()->car;
                if (driven->finished) {
                    float speed = driven->topSpeed;
                    gt2k_game::recordMachineTest(test, carBestLapTime(reinterpret_cast<unsigned int>(driven)),
                                                 reinterpret_cast<const gt2k_game::MachineTestCar *>(car),
                                                 courseKey, speed);
                }
                RUN_DEMO_RACE(&race, 1);
                break;
            }
            case RACE_MENU_REPLAY:
                organization->menuActive = false;
                RUN_DEMO_RACE(&race, 1);
                break;
            case RACE_MENU_SAVE_REPLAY:
                showRaceRecord(RECORD_DIALOG_SAVE_REPLAY, courseKey, carKey, const_cast<char *>(raceName),
                               organization);
                break;
            case RACE_MENU_SETTING:
                if (runSettingMenu(courseKey, organization)) {
                    raceOrgCopyCarEquipment(organization->organization(), 0,
                                            reinterpret_cast<const CarEquipmentState *>(car->entry()));
                    resetRecordActivity(organization->organization(), 0);
                    text.disableLogger();
                    text.disableGhost();
                    text.disableReplay();
                }
                break;
            case RACE_MENU_OPTION:
                runOptionMenu();
                break;
            case RACE_MENU_LOAD_GHOST:
                showRaceRecord(RECORD_DIALOG_LOAD_GHOST, courseKey, carKey, const_cast<char *>(raceName),
                               organization);
                break;
            case RACE_MENU_SAVE_GHOST:
                showRaceRecord(RECORD_DIALOG_SAVE_GHOST, courseKey, carKey, const_cast<char *>(raceName),
                               organization);
                break;
            case RACE_MENU_LOGGER:
                runRaceLogger(reinterpret_cast<LoggedOrganization *>(organization), 1);
                break;
            case RACE_MENU_RECORDS:
                switch (test) {
                case gt2k_game::MACHINE_TEST_0_400:
                    {
                        RecordsMenuArg_0_400 arg;
                        launchRecords(&arg);
                    }
                    break;
                case gt2k_game::MACHINE_TEST_0_1000:
                    {
                        RecordsMenuArg_0_1000 arg;
                        launchRecords(&arg);
                    }
                    break;
                case gt2k_game::MACHINE_TEST_MAX_SPEED:
                    {
                        RecordsMenuArgMaxSpeed arg;
                        launchRecords(&arg);
                    }
                    break;
                }
                break;
            case RACE_MENU_EXIT:
                running = 0;
                break;
            }
        } while (running);
        delete organization;
        raceTally()->distance += distance;
    }
    releaseRaceSubsystems();
    return 0;
}

// Runs a license test: its menu, the attempts and the license they may earn, until
// the player leaves.
int runLicenseTest() {
    allocateRaceSubsystems(reinterpret_cast<void *>(0x20000), 2);
    int group = -1;
    const char *raceName = session()->raceName;
    int best = 3;
    int license;
    int flags;
    gt2k_race::selectRaceByCode(raceName);
    flags = 0;
    {
        LicenseRaceInfo info;
        info.setThirdOption(options()->raceOptions[0]);
        info.setAutomatic(automaticShift());
        selectRaceInfo(&info, carDatabaseKey(raceName));
        LicenseTestCar car;
        EntryCarSpec *spec = &car;
        info.loadPreset(spec);
        spec->selected = EntrySelected;
        info.setCar(spec);
        LaunchOrganization *organization = createLaunchOrganization(&info);
        LicenseTestRace race;
        race.organization = organization;
        unsigned long carKey = car.id;
        unsigned long courseKey = raceInformationResolvedId(&info);
        LaunchOrganization::Finish finish;
        int category;
        LicenseTest test;
        parseRaceCode(raceName, reinterpret_cast<RaceCategory *>(&category), reinterpret_cast<int *>(&test));
        switch (category) {
        case 9: group = 0; break;
        case 10: group = 1; break;
        case 11: group = 2; break;
        case 12: group = 3; break;
        case 13: group = 4; break;
        case 14: group = 5; break;
        }
        ShortMenuTextState text;
        text.setPage(&info);
        char menuName[32];
        copyLowercase(menuName, raceName);
        LicenseTestRace *launch = &race;
        int running = 1;
        const char *dialog = 0;
        ShortmenuDefinition menu;
        menu = raceMenus[RACE_MENU_PAGE_LICENSE];
        gt2k_race::loadDemoReplay(reinterpret_cast<RaceSolitaire *>(&race), raceName);
        do {
            organization->menuActive = true;
            int status = race.getStatus();
            organization->demoActive = true;
            race.setStatus(0);
            int choice = runLicenseShortMenu(&menu, &text, reinterpret_cast<int>(launch), menuName, dialog, 1);
            race.setStatus(status);
            dialog = 0;
            if (text.isGhostRecorded() && text.isGhostKept()) {
                onGhostRecord(organization, 0, 0);
                text.setGhostRecorded(false);
                text.setGhostKept(false);
            }
            organization->menuActive = false;
            organization->demoActive = false;
            switch (choice) {
            case RACE_MENU_RESTART:
            case RACE_MENU_START: {
                copyRaceOptions(organization->settings);
                setDriverTireGrade(organization->handle(), options()->raceOptions[10], 0);
                raceOrgSetEntryAutomatic(organization->handle(), options()->raceOptions[0], 0);
                setDriverAutomatic(organization->handle(), automaticShift(), 0);
                RUN_DEMO_RACE(&race, 0);
                text.enableReplay();
                organization->entries->base()->sortByRank();
                finish = organization->finish;
                if (finish.isBest()) {
                    refreshRacePageModel(organization);
                    text.enableLogger();
                    text.enableGhost();
                }
                if (finish.isRecord()) {
                    text.setGhostRecorded(true);
                    if (options()->raceOptions[5]) {
                        text.setGhostKept(true);
                        dialog = 0;
                    } else {
                        text.setGhostKept(false);
                        dialog = "ghost_dlg";
                    }
                } else if (!organization->entries->player()->car->finished) {
                    gt2k_race::loadDemoReplay(reinterpret_cast<RaceSolitaire *>(&race), raceName);
                    text.disableReplay();
                }
                unsigned int time = carBestLapTime(reinterpret_cast<unsigned int>(organization->entries->player()->car));
                if (time == NO_LAP_TIME) break;
                int medal = gt2k_race::recordLicenseFinish(
                    reinterpret_cast<gt2k_race::LicenseFinish *>(organization), raceName, &license, &flags);
                if (medal == -1) break;
                if (medal < best) best = medal;
                if (time > MAX_ENCODED_TIME) break;
                int rank = licenses()->insertTime(group, test, time);
                if (rank < 0) break;
                {
                    char driver[64];
                    runNameEntry(driver);
                    licenses()->insertCarCode(group, test, driver, rank);
                    GarageCar resultCar;
                    loadCarFlags(static_cast<CarInformation *>(&resultCar), car.id);
                    RecordDriverName encoded;
                    gt2k_game::encodeTestRecord(encoded.name, time,
                                                reinterpret_cast<const gt2k_game::MachineTestCar *>(&resultCar),
                                                courseKey, LICENSE_TEST_CODE, driver);
                    licenses()->insertDriverName(group, test, encoded.name, rank);
                }
                break;
            }
            case RACE_MENU_REPLAY:
                RUN_DEMO_RACE(&race, 1);
                break;
            case RACE_MENU_LOAD_GHOST:
                showRaceRecord(RECORD_DIALOG_LOAD_GHOST, courseKey, carKey, const_cast<char *>(raceName),
                               organization);
                break;
            case RACE_MENU_SAVE_GHOST:
                showRaceRecord(RECORD_DIALOG_SAVE_GHOST, courseKey, carKey, const_cast<char *>(raceName),
                               organization);
                break;
            case RACE_MENU_LOGGER:
                runRaceLogger(reinterpret_cast<LoggedOrganization *>(organization), 1);
                break;
            case RACE_MENU_OPTION:
                runOptionMenu();
                break;
            case RACE_MENU_RECORDS:
                {
                    RecordsMenuArgLicense arg(group, test);
                    launchRecords(&arg);
                }
                break;
            case RACE_MENU_DEMO: {
                // The demo sets its own driver's gearbox; only the Japanese release leaves it so.
#if GT3_DEMO_PRESERVES_TRANSMISSION
                bool automatic = organization->entries->player()->automatic;
#endif
                organization->demoActive = true;
                gt2k_race::loadDemoReplay(reinterpret_cast<RaceSolitaire *>(&race), raceName);
                RUN_DEMO_RACE(&race, 1);
#if GT3_DEMO_PRESERVES_TRANSMISSION
                organization->entries->player()->automatic = automatic;
#endif
                text.disableReplay();
                text.setGhostRecorded(false);
                text.setGhostKept(false);
                organization->demoActive = false;
                break;
            }
            case RACE_MENU_EXIT:
                running = 0;
                break;
            }
        } while (running);
        delete organization;
    }
    releaseRaceSubsystems();
    if (flags) {
        if (flags & LICENSE_GET_FLAG) launchLicenseGet(license);
    }
    if (licenses()->allGold(group) && best == 0) playUnlockedEndingMovies(raceName, -1);
    return 0;
}

// Runs a single race: its start menu, any practice, the race itself and its results,
// until the player leaves them.
int runArcadeRace() {
    allocateRaceSubsystems(reinterpret_cast<void *>(0x20000), 2);
    const char *raceName = session()->raceName;
    SessionCar *car = session()->battleCars[0];
    GTModeRaceInfo info;
    gt2k_race::selectRaceByCode(raceName);
    int place = -1;
    const EntryCarSpec *spec = car->entry();
    info.setCar(spec);
    info.setThirdOption(options()->raceOptions[0]);
    info.setAutomatic(automaticShift());
    selectRaceInfo(&info, carDatabaseKey(raceName));
    LaunchOrganization *organization = createLaunchOrganization(&info);

    ShortMenuTextState text;
    text.page = &info;
    if (organization->categoryType() == 2)
        text.disableFreeSession();
    unsigned long carKey = car->entry()->id;
    unsigned long courseKey = raceInformationResolvedId(&info);
    ShortmenuDefinition menu;
    menu = raceMenus[RACE_MENU_PAGE_EVENT];

    ArcadeRace *race = ::new (__builtin_alloca(sizeof(ArcadeRace))) ArcadeRace;
    race->organization = organization;
    gt2k_race::rankByPower(organization->grid());
    ArcadeRace *background = race;
    int distance = 0;
    gt2k_race::buildGridResults(organization->context(), resultTable(&text), 1);
    int running = 1;
    text.totalLapCount = info.rules()->laps;
    do {
        organization->menuActive = 1;
        race->begin(2);
        int choice = runShortMenu(&menu, &text, reinterpret_cast<int>(background), 0, 0);
        race->finish();
        organization->menuActive = 0;
        switch (choice) {
        case RACE_MENU_START: {
            place = -1;
            ++raceTally()->started;
            copyRaceOptions(organization->settings);
            setDriverTireGrade(organization->handle(), options()->raceOptions[10], 0);
            raceOrgSetEntryAutomatic(organization->handle(), options()->raceOptions[0], 0);
            setDriverAutomatic(organization->handle(), automaticShift(), 0);
            reinterpret_cast<RaceRecordHolder *>(car)->storeToEntry(organization->list(), 0);
            race->run(0);
            distance += reinterpret_cast<RaceRecordHolder *>(car)->loadFromEntry(organization->list(), 0);
            text.enableReplay();
            if (organization->entries->player()->car->finished) {
                organization->entries->base()->sortByRank();
                place = organization->findIndex(0);
                int money = getRacePrizeMoney(organization->event, place);
                int prizeCategory = organization->rules()->prizeCategory;
                if (organization->entries->count >= 6) {
                    if (place <= 2)
                        launchRacePrize(money, place, prizeCategory, 0);
                    else
                        launchRacePrize(money, place, prizeCategory, 1);
                } else if (place == 0) {
                    launchRacePrize(money, 0, prizeCategory, 0);
                }
                improveCourseRank(place, reinterpret_cast<int>(raceName));
                if (place == 0) ++raceTally()->won;
                gt2k_race::buildRaceResults(organization->context(), resultTable(&text), 1);
            } else {
                text.clearResults();
            }
            race->run(1);
            menu = raceMenus[RACE_MENU_PAGE_EVENT_RESULT];
            background = 0;
            break;
        }
        case RACE_MENU_PRACTICE: {
            race->~ArcadeRace();
            {
                PracticeRace practice;
                practice.organization = organization;
                copyRaceOptions(organization->settings);
                raceOrgSetEntryAutomatic(organization->handle(), options()->raceOptions[0], 0);
                setDriverAutomatic(organization->handle(), automaticShift(), 0);
                organization->menuActive = 0;
                practice.run(0);
                gt2k_race::rankByTime(organization->grid());
                gt2k_race::buildGridResults(organization->context(), resultTable(&text), 0);
            }
            race = ::new (race) ArcadeRace;
            race->organization = organization;
            break;
        }
        case RACE_MENU_SETTING:
            if (runSettingMenu(courseKey, organization)) {
                raceOrgCopyCarEquipment(organization->organization(), 0,
                                        reinterpret_cast<const CarEquipmentState *>(spec));
                resetRecordActivity(organization->organization(), 0);
            }
            break;
        case RACE_MENU_OPTION:
            runOptionMenu();
            break;
        case RACE_MENU_REPLAY:
            race->run(1);
            break;
        case RACE_MENU_SAVE_REPLAY:
            showRaceRecord(RECORD_DIALOG_SAVE_REPLAY, courseKey, carKey, const_cast<char *>(raceName), organization);
            break;
        case RACE_MENU_EXIT:
            running = 0;
            break;
        }
    } while (running);
    if (race) race->~ArcadeRace();
    delete organization;
    raceTally()->distance += distance;
    releaseRaceSubsystems();
    if (place == 0) playUnlockedEndingMovies(raceName, 0);
    return 0;
}

// Runs a championship round by round; a saved one resumes at its latest results.
int runArcadeChampionship(void *saved) {
    allocateRaceSubsystems(reinterpret_cast<void *>(0x20000), 2);
    SessionCar *car = session()->battleCars[0];
    ShortMenuTextState text;
    int prize;
    int won;
    const char *seriesName;
    {
        SeriesInfo info;
        LaunchOrganization *organization;
        info.setCar(car->entry());
        if (!saved) {
            const char *raceName = session()->raceName;
            gt2k_race::selectRaceByCode(raceName);
            info.selectRound(raceName, 0);
            organization = createLaunchOrganization(&info);
            delete organization;
        } else {
            resumeChampionship(&info);
            gt2k_race::selectRaceByCode(info.round);
            info.selectRound(info.round, 1);
            info.keepGrid();
        }
        reinterpret_cast<SingleRaceInfo &>(info).automatic = automaticShift();
        reinterpret_cast<SingleRaceInfo &>(info).thirdOption = options()->raceOptions[0];
        unsigned long carKey = car->entry()->id;
        unsigned long courseKey = raceInformationResolvedId(&info);

        ChampionshipRace *race = ::new (__builtin_alloca(sizeof(ChampionshipRace))) ChampionshipRace;
        ChampionshipRace *background = race;
        organization = createLaunchOrganization(&info);
        race->organization = organization;
        info.restoreGrid(organization->organization());
        ShortmenuDefinition menu;
        if (!saved)
            menu = raceMenus[RACE_MENU_PAGE_SERIES];
        else
            menu = raceMenus[RACE_MENU_PAGE_SERIES_RESULT];
        text.lapIndex = info.current;
        int distance = 0;
        gt2k_race::buildSeriesResults(organization->context(), resultTable(&text), info.results());
        int running = 1;
        do {
            int laps = info.race()->rules()->laps;
            organization->menuActive = 1;
            text.totalLapCount = laps;
            race->begin(2);
            int choice = runShortMenu(&menu, &text, reinterpret_cast<int>(background), 0, 0);
            race->finish();
            organization->menuActive = 0;
            switch (choice) {
            case RACE_MENU_START: {
                ++raceTally()->started;
                raceOrgCopyCarEquipment(organization->organization(), 0,
                                        reinterpret_cast<const CarEquipmentState *>(car->entry()));
                LaunchEntries *entries = organization->entries;
                for (int i = 0; i < entries->count; ++i) {
                    LaunchEntry *entry = entries->entries[i];
                    entry->points = info.pointsOf(i);
                }
                copyRaceOptions(organization->settings);
                setDriverTireGrade(organization->handle(), options()->raceOptions[10], 0);
                raceOrgSetEntryAutomatic(organization->handle(), options()->raceOptions[0], 0);
                setDriverAutomatic(organization->handle(), automaticShift(), 0);
                reinterpret_cast<RaceRecordHolder *>(car)->storeToEntry(organization->list(), 0);
                race->run(0);
                distance += reinterpret_cast<RaceRecordHolder *>(car)->loadFromEntry(organization->list(), 0);
                text.enableReplay();
                if (organization->entries->player()->car->finished) {
                    int place = organization->findIndex(0);
                    int money = getRacePrizeMoney(organization->event, place);
                    int prizeCategory = organization->rules()->prizeCategory;
                    if (place <= 2)
                        launchRacePrize(money, place, prizeCategory, 0);
                    else
                        launchRacePrize(money, place, prizeCategory, 1);
                    improveCourseRank(place, reinterpret_cast<int>(info.round));
                    if (place == 0) ++raceTally()->won;
                    info.awardPoints(organization->organization());
                    gt2k_race::buildRaceResults(organization->context(), resultTable(&text), 1);
                } else {
                    info.awardOpponentPoints(organization->organization());
                }
                race->run(1);
                if (info.whenOver(1)) text.disableExit();
                menu = raceMenus[RACE_MENU_PAGE_SERIES_RESULT];
                background = 0;
                break;
            }
            case RACE_MENU_NEXT_ROUND:
                if (text.exitDisabled) {
                    running = 0;
                } else {
                    race->~ChampionshipRace();
                    info.advanceRound();
                    courseKey = raceInformationResolvedId(&info);
                    delete organization;
                    organization = createLaunchOrganization(&info);
                    info.restoreGrid(organization->organization());
                    race = ::new (race) ChampionshipRace;
                    race->organization = organization;
                    text.lapIndex = info.current;
                    gt2k_race::buildSeriesResults(organization->context(), resultTable(&text), info.results());
                    menu = raceMenus[RACE_MENU_PAGE_SERIES];
                    background = race;
                }
                break;
            case RACE_MENU_REPLAY:
                race->run(1);
                break;
            case RACE_MENU_PRACTICE:
                race->~ChampionshipRace();
                info.setCar(car->entry());
                {
                    PracticeRace practice;
                    practice.organization = organization;
                    copyRaceOptions(organization->settings);
                    raceOrgSetEntryAutomatic(organization->handle(), options()->raceOptions[0], 0);
                    setDriverAutomatic(organization->handle(), automaticShift(), 0);
                    reinterpret_cast<RaceRecordHolder *>(car)->storeToEntry(organization->list(), 0);
                    practice.run(0);
                    distance += reinterpret_cast<RaceRecordHolder *>(car)->loadFromEntry(organization->list(), 0);
                    if (carBestLapTime(reinterpret_cast<unsigned int>(organization->entries->player()->car)) != 359999999)
                        info.restoreGridByLap(organization->organization());
                }
                race = ::new (race) ChampionshipRace;
                race->organization = organization;
                gt2k_race::buildSeriesResults(organization->context(), resultTable(&text), info.results());
                break;
            case RACE_MENU_SETTING:
                if (runSettingMenu(courseKey, organization)) {
                    raceOrgCopyCarEquipment(organization->organization(), 0,
                                            reinterpret_cast<const CarEquipmentState *>(car->entry()));
                    resetRecordActivity(organization->organization(), 0);
                }
                break;
            case RACE_MENU_SAVE_REPLAY:
                showRaceRecord(RECORD_DIALOG_SAVE_REPLAY, courseKey, carKey, info.round, organization);
                break;
            case RACE_MENU_OPTION:
                runOptionMenu();
                break;
            case RACE_MENU_SAVE_GAME:
                info.saveRoster();
                showRaceRecord(RECORD_DIALOG_SAVE_GAME, courseKey, carKey, info.round, organization);
                resetChampionshipProgress(&info);
                break;
            case RACE_MENU_EXIT:
                running = 0;
                break;
            }
        } while (running);
        if (race) race->~ChampionshipRace();
        delete organization;
        raceTally()->distance += distance;
        prize = info.race()->rules()->seriesPrize * 100;
        if (usesHundredfoldCredits(&info)) prize *= 100;
        seriesName = info.series;
        won = checkChampionshipStanding(&info);
    }
    releaseRaceSubsystems();
    if (text.exitDisabled && won) {
        launchTrophyGet(prize, -1);
        improveCourseRank(0, reinterpret_cast<int>(seriesName));
        playUnlockedEndingMovies(seriesName, 0);
    }
    return 0;
}

void resetLapTimeLimit(int *out) {
    out[0] = 0x157529ff;
    out[1] = 0;
    out[2] = 0;
    out[3] = 0;
}

} // namespace gt2k_menu

void SplitTimerState::reset() {
    elapsed = 0;
    flags = 0;
    limit = 0x157529ff;
    extra = 0;
}
