#include "core/garage/event_times.h"
#include "core/garage/race_category.h"
#include "core/menu/arcade_args.h"
#include "core/menu/arcade_races.h"
#include "core/menu/race_launch.h"
#include "core/menu/race_record_dialog.h"
#include "core/race/race_time_state.h"
#include "core/records/machine_test_results.h"
#include "gt3/edition.h"
#include <new>
#include "core/menu/operator_base.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#define GT3_EMIT_RECORDS_MENU_ARG_RTTI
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
#include "core/menu/smart_index_double_range.h"
#include "core/menu/shortmenu_control_type.h"

int ensureTireStage10(EntryParts *car);
int ensureTireStage11(EntryParts *car);
unsigned long setRaceSelectionSlot(unsigned int info);
void setRaceInformationOverrideId(void *info, unsigned long id);
void setupFreeRun(void *race, int mode);
void setupTimeTrial(void *race, int mode);
void finalizeSolitaireRace(RaceSolitaire *race);
extern "C" void select__18SinglePlayerCourseUl(void *info, unsigned long course);
extern const int equipmentDatabaseDispatch[], equipmentDispatch[];

namespace gt2k_race {
int loadDemoReplay(RaceSolitaire *race, const char *name);
}

// Destructors take an implicit mode parameter on both normal and unwind paths;
// alias them to the existing free-function ABI names.
__asm__("_$_Q29gt2k_menu14ArcadeRaceInfo = race_arcade_info_dtor__FPvi");
__asm__("_$_Q29gt2k_menu13SingleCarRace = race_arcade_dtor__FPvi");
__asm__("_$_Q29gt2k_menu11FreeRunInfo = destroyFreeRunInfo__FP14RaceInfoHeaderi");
__asm__("_$_Q29gt2k_menu11FreeRunRace = destroyFreeRunMode__FPvi");
__asm__("_$_Q29gt2k_menu13TimeTrialInfo = destroySolitaireInfo__FP14RaceInfoHeaderi");
__asm__("_$_Q29gt2k_menu13TimeTrialRace = destroyTimeTrialMode__FPvi");

/* A car and its fitted parts, passed by value with the database that describes them. */
struct CarPartsData {
    unsigned long id;
    unsigned char settings[456];
};

struct CarPartsDatabase {
    void *tables;
    const char *names, *descriptions;
    const int *dispatch;

    CarPartsDatabase(const CarPartsDatabase &source) {
        dispatch = equipmentDatabaseDispatch;
        tables = source.tables;
        names = source.names;
        descriptions = source.descriptions;
    }
};

struct EquippedCar : CarPartsData, CarPartsDatabase {
    bool selected;

    EquippedCar(const EquippedCar &source)
        : CarPartsData(source), CarPartsDatabase(source), selected(source.selected) {
        dispatch = equipmentDispatch;
    }
    ~EquippedCar();
};

namespace gt2k_menu {

/* The player's choices in a race the arcade menu starts. */
#define ARCADE_DRIVER_ACCESSORS \
    RaceBattleDriver driver; \
    void setAutomatic(int value) { driver.setFirstOption(value); } \
    void setHandling(int value) { driver.setSecondOption(value); } \
    void setThirdOption(int value) { driver.setThirdOption(value); }

struct ArcadeRaceInfo : RaceInformation {
    ARCADE_DRIVER_ACCESSORS
    ArcadeRaceInfo() __asm__("race_arcade_info_ctor__FPv");
    virtual ~ArcadeRaceInfo();
    void setCar(EquippedCar car) __asm__("setSinglePlayerEquipment__14PlayerInfoViewG17CarEquipmentState");
};

struct FreeRunInfo : RaceInformation {
    ARCADE_DRIVER_ACCESSORS
    FreeRunInfo() __asm__("constructFreeRunInfo__FP14RaceInfoHeader");
    virtual ~FreeRunInfo();
    void setCar(EquippedCar car) __asm__("setSolitaireEquipment__14PlayerInfoViewG17CarEquipmentState");
};

struct TimeTrialInfo : RaceInformation {
    ARCADE_DRIVER_ACCESSORS
    TimeTrialInfo() __asm__("__13SolitaireInfo");
    virtual ~TimeTrialInfo();
    void setCar(EquippedCar car) __asm__("setSolitaireEquipment__14PlayerInfoViewG17CarEquipmentState");
};

#undef ARCADE_DRIVER_ACCESSORS

static inline EventTimeSet *eventTimes() {
    return reinterpret_cast<EventTimeSet *>(reinterpret_cast<char *>(gt2k_game::getGameStatus()) + 0x23bb8);
}
static inline EntryParts *parts(SessionCar *car) {
    return reinterpret_cast<EntryParts *>(car->entry());
}
static inline EquippedCar &equipment(SessionCar *car) {
    return *reinterpret_cast<EquippedCar *>(car->entry());
}
static inline RaceRecordHolder *odometer(SessionCar *car) {
    return reinterpret_cast<RaceRecordHolder *>(car);
}

/* Only a car brought from a garage can be set up between races, and it alone keeps
   an odometer. */
static inline bool drivesOwnCar(const ShortMenuTextState &text) {
    return text.settingDisabled == false;
}

ShortmenuDefinition arcadeResultMenu[3] = {
    { "menu/qm_arc_result.mbl", "root", 22 },
    { "menu/qm_arc_tt_free.mbl", "root", 21 },
    { "menu/qm_arc_tt_ltd.mbl", "root", 21 },
};

// Runs a single race from the arcade menu: the race itself, then the result menu
// until the player leaves it.
int runArcadeRace(ArcadeArgs *args) {
    allocateRaceSubsystems(reinterpret_cast<void *>(0x20000), 2);
    SessionCar *car = session()->battleCars[0];
    const char *course = reinterpret_cast<const char *>(args->course);
    const char *raceCode = reinterpret_cast<const char *>(args->raceCode);
    gt2k_race::selectRaceByCode(raceCode);
    int place;
    {
        ShortMenuTextState text;
        place = -1;
        ArcadeRaceInfo info;

        // A car brought from a garage keeps its own color and tires.
        if (!session()->garageCars[0]) {
            car->entry()->selected = EntrySelected;
            car->entry()->setColorIndex(args->firstColor);
            if (args->firstHandling) ensureTireStage11(parts(car));
            else ensureTireStage10(parts(car));
            text.settingDisabled = true;
        } else {
            equipment(car).selected = false;
            text.settingDisabled = false;
        }
        info.setCar(equipment(car));
        info.setThirdOption(options()->raceOptions[0]);
        info.setHandling(args->firstHandling);
        info.setAutomatic(args->firstAutomatic);
        selectRaceInfo(&info, carDatabaseKey(raceCode));
        select__18SinglePlayerCourseUl(&info, carDatabaseKey(course));
        LaunchOrganization *organization = createLaunchOrganization(&info);
        unsigned long carKey = car->entry()->id;
        unsigned long courseKey = setRaceSelectionSlot(reinterpret_cast<unsigned int>(&info));
        text.page = &info;
        SingleCarRace race;
        race.organization = organization;
        SingleCarRace *launch = &race;
        ShortmenuDefinition menu;
        int distance = 0;
        int running = 1;
        int state = RACE_MENU_START;
        do {
            if (state != RACE_MENU_START) state = runShortMenu(&menu, &text, 0, 0, 0);
            switch (state) {
            case RACE_MENU_RESTART:
            case RACE_MENU_START:
                place = -1;
                copyRaceOptions(organization->settings);
                if (drivesOwnCar(text)) odometer(car)->storeToEntry(organization->list(), 0);
                if (!drivesOwnCar(text)) {
                    setDriverGhost(organization->handle(), options()->driverGhost, 0);
                    setDriverHuman(organization->handle(), options()->driverHuman, 0);
                }
                setDriverAutomatic(organization->handle(), args->firstAutomatic, 0);
                setDriverTireGrade(organization->handle(), options()->raceOptions[10], 0);
                raceOrgSetEntryAutomatic(organization->handle(), options()->raceOptions[0], 0);
                launch->run(0);
                if (drivesOwnCar(text)) distance += odometer(car)->loadFromEntry(organization->list(), 0);
                text.enableReplay();
                if (organization->entries->player()->car->finished) {
                    organization->entries->base()->sortByRank();
                    place = organization->findIndex(0);
                    int prizeCategory = organization->rules()->prizeCategory;
                    if (place == 0) launchRacePrize(0, 0, prizeCategory, 0);
                    gt2k_race::buildRaceResults(organization->context(), resultTable(&text), 1);
                    eventTimes()->improve(raceCode, courseKey, place);
                } else {
                    text.clearResults();
                }
                launch->run(1);
                menu = arcadeResultMenu[0];
                state = 0;
                break;
            case RACE_MENU_REPLAY:
                launch->run(1);
                break;
            case RACE_MENU_OPTION:
                runOptionMenu();
                break;
            case RACE_MENU_SAVE_REPLAY:
                showRaceRecord(RECORD_DIALOG_SAVE_REPLAY, courseKey, carKey, const_cast<char *>(raceCode),
                               organization);
                break;
            case RACE_MENU_EXIT:
                running = 0;
                break;
            default:
                running = 0;
                break;
            }
        } while (running);
        delete organization;
        raceTally()->distance += distance;
    }
    releaseRaceSubsystems();
    if (place >= 0) playUnlockedEndingMovies(raceCode, -1);
    return 0;
}

// Runs free laps on a course until the player leaves the menu between them, keeping
// the best lap times and the ghosts that go with them.
int runGtModeEvent(void *event, int useOptionShift) {
    ArcadeArgs *args = static_cast<ArcadeArgs *>(event);
    allocateRaceSubsystems(reinterpret_cast<void *>(0x20000), 2);
    SessionCar *car = session()->battleCars[0];
    const char *course = reinterpret_cast<const char *>(args->course);
    const char *raceCode = reinterpret_cast<const char *>(args->raceCode);
    gt2k_race::selectRaceByCode(raceCode);
    {
        ShortMenuTextState text;
        FreeRunInfo info;

        // A car brought from a garage keeps its own color and tires.
        if (!session()->garageCars[0]) {
            car->entry()->selected = EntrySelected;
            car->entry()->setColorIndex(args->firstColor);
            if (args->firstHandling) ensureTireStage11(parts(car));
            else ensureTireStage10(parts(car));
            text.settingDisabled = true;
        } else {
            equipment(car).selected = false;
            text.settingDisabled = false;
        }
        info.setCar(equipment(car));
        info.setThirdOption(options()->raceOptions[0]);
        info.setHandling(args->firstHandling);
        info.setAutomatic(args->firstAutomatic);
        selectRaceInfo(&info, carDatabaseKey(raceCode));
        setRaceInformationOverrideId(&info, carDatabaseKey(course));
        LaunchOrganization *organization = createLaunchOrganization(&info);
        unsigned long carKey = car->entry()->id;
        unsigned long courseKey = raceInformationResolvedId(&info);
        text.page = &info;
        FreeRunRace race(course);
        race.organization = organization;
        FreeRunRace *launch = &race;
        ShortmenuDefinition menu;
        LaunchOrganization::Finish finish;
        menu = arcadeResultMenu[1];
        int distance = 0;
        int running = 1;
        const char *dialog = 0;
        do {
            {
                RaceTimeState result;
                LapTimeState lap;
                TimeAttackRecordSet *records = &gt2k_game::getGameStatus()->freeTTRecords;
                for (int i = 0; i < 3; ++i) {
                    result.carKey = records->getCarId(course, i);
                    text.results[i] = result;
                }
                for (int i = 0; i < 3; ++i) {
                    lap.maxTimeMs = records->getTime(course, i);
                    text.laps[i] = lap;
                }
            }
            organization->menuActive = true;
            setupFreeRun(launch, 2);
            int choice = runShortMenu(&menu, &text, reinterpret_cast<int>(launch), 0, dialog);
            dialog = 0;
            if (text.ghostRecorded && text.flag) {
                onGhostRecord(organization, 1, 0);
                text.ghostRecorded = false;
                text.flag = false;
            }
            finalizeSolitaireRace(launch->solitaire());
            organization->menuActive = false;
            switch (choice) {
            case RACE_MENU_START: {
                copyRaceOptions(organization->settings);
                if (drivesOwnCar(text)) odometer(car)->storeToEntry(organization->list(), 0);
                if (!drivesOwnCar(text)) {
                    setDriverGhost(organization->handle(), options()->driverGhost, 0);
                    setDriverHuman(organization->handle(), options()->driverHuman, 0);
                }
                if (useOptionShift) setDriverAutomatic(organization->handle(), automaticShift(), 0);
                else setDriverAutomatic(organization->handle(), args->firstAutomatic, 0);
                setDriverTireGrade(organization->handle(), options()->raceOptions[10], 0);
                raceOrgSetEntryAutomatic(organization->handle(), options()->raceOptions[0], 0);
                launch->run(0);
                if (drivesOwnCar(text)) distance += odometer(car)->loadFromEntry(organization->list(), 0);
                organization->entries->base()->sortByRank();
                finish = organization->finish;
                text.enableReplay();
                if (finish.record && !options()->raceOptions[5]) {
                    text.ghostRecorded = true;
                    text.flag = false;
                    dialog = "ghost_dlg";
                }
                if (finish.best) {
                    refreshRacePageModel(organization);
                    text.loggerEnabled = true;
                    text.ghostEnabled = true;
                }
                unsigned int time = carBestLapTime(reinterpret_cast<unsigned int>(organization->entries->player()->car));
                if (time <= 0x3fffff) {
                    int rank = gt2k_game::getGameStatus()->freeTTRecords.insertTime(course, time);
                    if (rank >= 0) {
                        char name[64];
                        runNameEntry(name);
                        gt2k_game::getGameStatus()->freeTTRecords.insertCarCode(course, name, rank);
                        gt2k_game::getGameStatus()->freeTTRecords.insertCarId(course, carKey, rank);
                        char code[64];
                        gt2k_game::encodeTestRecord(code, time, reinterpret_cast<gt2k_game::MachineTestCar *>(car),
                                                    courseKey, 1, name);
                        gt2k_game::getGameStatus()->freeTTRecords.insertDriverName(course, code, rank);
                    }
                }
                launch->run(1);
                break;
            }
            case RACE_MENU_REPLAY:
                launch->run(1);
                break;
            case RACE_MENU_RECORDS: {
                RecordsMenuArgFreeTT records(course);
                launchRecords(&records);
                break;
            }
            case RACE_MENU_SETTING:
                if (runSettingMenu(courseKey, organization)) {
                    raceOrgCopyCarEquipment(organization->organization(), 0,
                                            reinterpret_cast<const CarEquipmentState *>(car->entry()));
                    resetRecordActivity(organization->organization(), 0);
                    text.loggerEnabled = false;
                    text.ghostEnabled = false;
                    text.replayEnabled = false;
                }
                break;
            case RACE_MENU_LOAD_GHOST:
                showRaceRecord(RECORD_DIALOG_LOAD_GHOST, courseKey, carKey, const_cast<char *>(raceCode),
                               organization);
                break;
            case RACE_MENU_SAVE_GHOST:
                showRaceRecord(RECORD_DIALOG_SAVE_GHOST, courseKey, carKey, const_cast<char *>(raceCode),
                               organization);
                break;
            case RACE_MENU_LOGGER:
                runRaceLogger(reinterpret_cast<LoggedOrganization *>(organization), 1);
                break;
            case RACE_MENU_OPTION:
                runOptionMenu();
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

inline RecordsMenuArgCompulsory::RecordsMenuArgCompulsory(int courseIndex) : m_courseIndex(courseIndex) {}

// Runs one of the time trials with its fixed car until the player leaves the menu
// between the attempts.
int runTimeTrial(ArcadeArgs *args) {
    allocateRaceSubsystems(reinterpret_cast<void *>(0x20000), 2);
    SessionCar *car = session()->battleCars[0];
    int won = 0;
    const char *raceCode = reinterpret_cast<const char *>(args->raceCode);
    gt2k_race::selectRaceByCode(raceCode);
    {
        RaceCategory category;
        int index = -1;
        parseRaceCode(raceCode, &category, &index);
        ShortMenuTextState text;
        TimeTrialInfo info;
        car->entry()->selected = EntrySelected;
        car->entry()->setColorIndex(args->firstColor);
        text.settingDisabled = true;
        info.setCar(equipment(car));
        info.setThirdOption(options()->raceOptions[0]);
        info.setHandling(args->firstHandling);
        info.setAutomatic(args->firstAutomatic);
        selectRaceInfo(&info, carDatabaseKey(raceCode));
        LaunchOrganization *organization = createLaunchOrganization(&info);
        TimeTrialRace race(index);
        race.organization = organization;
        TimeTrialRace *launch = &race;
        unsigned long carKey = car->entry()->id;
        unsigned long courseKey = raceInformationResolvedId(&info);
        text.page = &info;
        ShortmenuDefinition menu;
        LaunchOrganization::Finish finish;
        menu = arcadeResultMenu[2];
        int running = 1;
        const char *dialog = 0;
        do {
            {
                LapTimeState lap;
                TrialRecordSet *records = &gt2k_game::getGameStatus()->compulsoryRecords;
                for (int i = 0; i < 3; ++i) {
                    lap.maxTimeMs = records->getTime(index, i);
                    lap.carCode = reinterpret_cast<int>(records->getCarCode(index, i));
                    text.laps[i] = lap;
                }
            }
            organization->menuActive = true;
            setupTimeTrial(launch, 2);
            int choice = runShortMenu(&menu, &text, reinterpret_cast<int>(launch), 0, dialog);
            dialog = 0;
            if (text.ghostRecorded && text.flag) {
                onGhostRecord(organization, 0, 0);
                text.ghostRecorded = false;
                text.flag = false;
            }
            finalizeSolitaireRace(launch->solitaire());
            organization->menuActive = false;
            switch (choice) {
            case RACE_MENU_START: {
                copyRaceOptions(organization->settings);
                setDriverAutomatic(organization->handle(), args->firstAutomatic, 0);
                setDriverTireGrade(organization->handle(), options()->raceOptions[10], 0);
                raceOrgSetEntryAutomatic(organization->handle(), options()->raceOptions[0], 0);
#if GT3_REPLAY_FULL_CAR_SETTINGS
                // Only Europe lets the ghost and human options apply to a time trial.
                int ghost = options()->driverGhost;
                setDriverGhost(organization->handle(), ghost, 0);
                int human = options()->driverHuman;
                setDriverHuman(organization->handle(), human, 0);
#endif
                launch->run(0);
                organization->entries->base()->sortByRank();
                finish = organization->finish;
                text.enableReplay();
                if (finish.record) {
                    text.ghostRecorded = true;
                    if (options()->raceOptions[5]) {
                        text.flag = true;
                        dialog = 0;
                    } else {
                        text.flag = false;
                        dialog = "ghost_dlg";
                    }
                }
                if (finish.best) {
                    refreshRacePageModel(organization);
                    text.loggerEnabled = true;
                    text.ghostEnabled = true;
                }
                unsigned int time = carBestLapTime(reinterpret_cast<unsigned int>(organization->entries->player()->car));
                // An unfinished attempt has no time to record, only a replay to show.
                if (time == 359999999) {
                    launch->run(1);
                    break;
                }
                // A passcode carries the result in 22 bits.
                if (time <= 0x3fffff) {
                    int rank = gt2k_game::getGameStatus()->compulsoryRecords.insertTime(index, time);
                    if (rank == 0) won = 1;
                    if (rank >= 0) {
                        char name[64];
                        runNameEntry(name);
                        gt2k_game::getGameStatus()->compulsoryRecords.insertCarCode(index, name, rank);
                        char code[64];
                        gt2k_game::encodeTestRecord(code, time, reinterpret_cast<gt2k_game::MachineTestCar *>(car),
                                                    courseKey, 0, name);
                        gt2k_game::getGameStatus()->compulsoryRecords.insertDriverName(index, code, rank);
                    }
                }
                launch->run(1);
                break;
            }
            case RACE_MENU_DEMO: {
#if GT3_DEMO_PRESERVES_TRANSMISSION
                // The demo sets its own driver's gearbox; the Japanese release leaves it set.
                bool automatic = organization->entries->player()->automatic;
#endif
                organization->demoActive = true;
                gt2k_race::loadDemoReplay(race.solitaire(), raceCode);
                race.run(1);
#if GT3_DEMO_PRESERVES_TRANSMISSION
                organization->entries->player()->automatic = automatic;
#endif
                text.replayEnabled = false;
                text.ghostRecorded = false;
                text.flag = false;
                organization->demoActive = false;
                break;
            }
            case RACE_MENU_REPLAY:
                launch->run(1);
                break;
            case RACE_MENU_RECORDS: {
                RecordsMenuArgCompulsory records(index);
                launchRecords(&records);
                break;
            }
            case RACE_MENU_LOAD_GHOST:
                showRaceRecord(RECORD_DIALOG_LOAD_GHOST, courseKey, carKey, const_cast<char *>(raceCode),
                               organization);
                break;
            case RACE_MENU_SAVE_GHOST:
                showRaceRecord(RECORD_DIALOG_SAVE_GHOST, courseKey, carKey, const_cast<char *>(raceCode),
                               organization);
                break;
            case RACE_MENU_LOGGER:
                runRaceLogger(reinterpret_cast<LoggedOrganization *>(organization), 1);
                break;
            case RACE_MENU_OPTION:
                runOptionMenu();
                break;
            case RACE_MENU_EXIT:
                running = 0;
                break;
            }
        } while (running);
        delete organization;
    }
    releaseRaceSubsystems();
    if (won) playUnlockedEndingMovies(raceCode, -1);
    return 0;
}

} // namespace gt2k_menu

void LapTimeState::reset() {
    carCode = 0;
    entryFlags = 0;
    maxTimeMs = 359999999;
    topSpeedBits = 0;
}

struct RaceResultTimeState {
    long long carKey;
    int totalTimeMs;
    int maxTimeMs;
    int didNotFinish;

    void reset();
};

void RaceResultTimeState::reset() {
    carKey = 0;
    totalTimeMs = 0;
    maxTimeMs = 359999999;
    didNotFinish = 0;
}
