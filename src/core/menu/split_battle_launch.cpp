#include <new>
#include "core/garage/setting_archive.h"
#include "core/menu/arcade_args.h"
#include "core/menu/menu_session.h"
#include "core/menu/race_record_dialog.h"
#include "core/menu/shortmenu_state.h"
#include "core/race/driver_options.h"
#include "core/menu/operator_base.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#include "core/menu/records_menu_arg_type.h"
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
#include "game/RaceBase.h"
#define GT3_EMIT_RACE_BATTLE_RTTI 1
#include "core/race/split_battle_info.h"
extern template class RaceBattleInformationT<8>;
#include "core/menu/smart_index_double_range.h"
#include "core/menu/shortmenu_control_type.h"

struct EntryParts;
int ensureTireStage10(EntryParts *car);
int ensureTireStage11(EntryParts *car);
unsigned int raceOrgSetEntryAutomatic(unsigned int organization, unsigned int option, unsigned int index);
unsigned long raceCategoryId(unsigned int course);
void allocateRaceSubsystems(void *size, int cars);
void setRaceInformationOverrideId(void *info, unsigned long id);
const char *raceCategoryPrefix(int category);
extern "C" unsigned long carDatabaseKey(const char *name);
extern "C" void selectRaceInfo(void *info, unsigned long race);
extern "C" void copyRaceOptions(int *settings);

namespace gt2k_race {
struct RaceResultContext;
struct RaceResultTable;
void buildRaceResults(RaceResultContext *race, RaceResultTable *results, int checkFinish);
}

// Destructors take an implicit mode parameter on both normal and unwind paths;
// alias them to the existing free-function ABI names.
__asm__("_$_Q29gt2k_menu15SplitBattleRace = destroySplitBattleMode__FPvi");
__asm__("_$_26RaceSplitBattleInformation = race_battle2_info_dtor__FPvi");

namespace gt2k_menu {

int runOptionMenu();

SplitOrganization *createSplitOrganization(RaceSplitBattleInformation *) __asm__("createOrganization__C15RaceInfoBuilder");

static inline gt2k_game::SoundConfig *options() {
    return &gt2k_game::getGameStatus()->soundConfig;
}

static inline EntryParts *parts(EntryCarSpec *spec) {
    return reinterpret_cast<EntryParts *>(spec);
}

struct TimeRecord {
    int value;
    int field4;
    int field8;
    int fieldC;
    void reset();
};

struct LapTimeRecord {
    long long value;
    int field8;
    int fieldC;
    int field10;
    void reset();
};

ShortmenuDefinition splitResultMenu = { "menu/qm_arc_2p_result.mbl", "root", 22 };

// Runs a two-player battle from the arcade menu: the race itself, then the
// result menu until the players leave it.
int runSplitBattle(ArcadeArgs *args) {
    enum { Exit = 1, Replay = 2, Restart = 3, Start = 6, Option = 8, SaveReplay = 9 };
    allocateRaceSubsystems(reinterpret_cast<void *>(0x20000), 2);
    SessionCar *firstCar = session()->battleCars[0];
    SessionCar *secondCar = session()->battleCars[1];
    gt2k_game::getGameStatus();
    const char *raceName = "yotsuya001";
    const char *course = reinterpret_cast<const char *>(args->course);
    RaceSplitBattleInformation info;
    selectRaceInfo(&info, carDatabaseKey(raceName));
    setRaceInformationOverrideId(&info, carDatabaseKey(course));

    // A car brought from a garage keeps its own color and tires.
    if (!session()->garageCars[0]) {
        firstCar->entry()->selected = EntrySelected;
        firstCar->entry()->setColorIndex(args->firstColor);
        if (args->firstHandling) ensureTireStage11(parts(firstCar->entry()));
        else ensureTireStage10(parts(firstCar->entry()));
    } else {
        firstCar->entry()->selected = EntryUnselected;
    }
    info.setCar(0, firstCar->entry());
    info.setFirstOption(0, args->firstAutomatic);
    info.setSecondOption(0, args->firstHandling);
    info.setThirdOption(0, options()->raceOptions[0]);

    if (!session()->garageCars[1]) {
        secondCar->entry()->selected = EntrySelected;
        secondCar->entry()->setColorIndex(args->secondColor);
        if (args->secondHandling) ensureTireStage11(parts(secondCar->entry()));
        else ensureTireStage10(parts(secondCar->entry()));
    } else {
        secondCar->entry()->selected = EntryUnselected;
    }
    info.setCar(1, secondCar->entry());
    info.setFirstOption(1, args->secondAutomatic);
    info.setSecondOption(1, args->secondHandling);
    info.setThirdOption(1, options()->raceOptions[1]);

    SplitOrganization *organization = createSplitOrganization(&info);
    ShortMenuTextState text;
    SplitBattleRace race;
    race.organization = organization;
    ShortmenuDefinition menu;
    int running = 1;
    int state = Start;
    do {
        if (state != Start) state = runShortMenu(&menu, &text, 0, 0, 0);
        switch (state) {
        case Exit:
            running = 0;
            break;
        case Replay:
            race.run(1);
            break;
        case Restart:
        case Start: {
            unsigned int entries = reinterpret_cast<unsigned int>(organization);
            copyRaceOptions(organization->settings);
            if (!session()->garageCars[0]) {
                setDriverGhost(entries, options()->driverGhost, 0);
                setDriverHuman(entries, options()->driverHuman, 0);
            }
            setDriverAutomatic(entries, args->firstAutomatic, 0);
            setDriverTireGrade(entries, options()->raceOptions[10], 0);
            raceOrgSetEntryAutomatic(entries, options()->raceOptions[0], 0);
            if (!session()->garageCars[1]) {
                setDriverGhost(entries, options()->driverGhost, 1);
                setDriverHuman(entries, options()->driverHuman, 1);
            }
            setDriverAutomatic(entries, args->secondAutomatic, 1);
            setDriverTireGrade(entries, options()->secondTireGrade, 1);
            raceOrgSetEntryAutomatic(entries, options()->raceOptions[1], 1);
            race.run(0);
            gt2k_race::buildRaceResults(reinterpret_cast<gt2k_race::RaceResultContext *>(organization),
                                        reinterpret_cast<gt2k_race::RaceResultTable *>(&text), 0);
            text.enableReplay();
            race.run(1);
            menu = splitResultMenu;
            state = 0;
            break;
        }
        case Option:
            runOptionMenu();
            break;
        case SaveReplay: {
            RaceRecordCode code;
            code.prefix = raceCategoryPrefix(2);
            code.index = -1;
            code.category = 2;
            CourseArena *arena = lendCourseArena(organization);
            void *storage = arena->alloc();
            int capacity = arena->capacity();
            runRecordDialog(RECORD_DIALOG_SAVE_REPLAY, raceCategoryId(organization->course), 0xffffffffUL, &code,
                            storage, capacity, code.category, code.index, 0);
            arena->free(storage);
            break;
        }
        }
    } while (running);
    leaveRace(organization);
    return 0;
}

void TimeRecord::reset() {
    value = 0x157529ff;
    field4 = 0;
    field8 = 0;
    fieldC = 0;
}

void LapTimeRecord::reset() {
    value = 0;
    field8 = 0;
    fieldC = 0x157529ff;
    field10 = 0;
}

} // namespace gt2k_menu
