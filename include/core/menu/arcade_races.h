#ifndef GT3_CORE_MENU_ARCADE_RACES_H
#define GT3_CORE_MENU_ARCADE_RACES_H

#include "core/menu/race_launch.h"
#include "gt3/edition.h"
#include "gt3/edition_manifest.h"

struct RaceSolitaire;

namespace gt2k_menu {

/* The races the arcade menu starts, each built in place by its own mode. */
enum {
    singleCarRaceSize = GT3_SELECT_EDITION(0x34580, 0x31580, 0x34580),
    freeRunRaceSize = GT3_SELECT_EDITION(0x3a880, 0x31880, 0x3ac80),
    timeTrialRaceSize = GT3_SELECT_EDITION(0x48a80, 0x3fa80, 0x48e80)
};

template <int Size>
struct LaunchRace {
    void *dispatch;
    LaunchOrganization *organization;
    char raceState[Size - 8];

    void run(int mode) {
        RUN_DEMO_RACE(this, mode);
    }
    RaceSolitaire *solitaire() { return reinterpret_cast<RaceSolitaire *>(this); }
};

struct SingleCarRace : LaunchRace<singleCarRaceSize> {
    SingleCarRace() __asm__("__10RaceArcade");
    ~SingleCarRace();
};

struct FreeRunRace : LaunchRace<freeRunRaceSize> {
    explicit FreeRunRace(const char *course) __asm__("__11RaceFreeRuni");
    ~FreeRunRace();
};

struct TimeTrialRace : LaunchRace<timeTrialRaceSize> {
    explicit TimeTrialRace(int index) __asm__("__13RaceTimeTriali");
    ~TimeTrialRace();
};

} // namespace gt2k_menu

#endif
