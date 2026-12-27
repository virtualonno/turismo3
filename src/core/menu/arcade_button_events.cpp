#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#include "core/menu/smart_index_double_range.h"
#include "core/system/link_protocol.h"
#include "core/garage/tuning_garage.h"
#include "core/menu/arcade_labels.h"
#include "core/menu/page_command.h"
#include "core/menu/page_manager.h"

pdi1394 *currentPortMap();
int garageNamesMatch(const char *a, const char *b);

namespace gt2k_menu {

extern int linkFramesLeft;
extern int g_loggerRenderFlagA;
extern int g_loggerRenderFlagB;

struct TumbleCarHelpers;
void selectGarageCar(TumbleCarHelpers *page) __asm__("selectGarageCar__Q29gt2k_menu16TumbleCarHelpers");

// The mode buttons name their events after the modes.
void selectMode(ArcadeLabels *page, PageCommand *command) {
    page->selectByName(command->eventName);
}

void ArcadeLabels::selectByName(const char *name) {
    do {
        if (garageNamesMatch(name, "single_race")) {
            mode = 0;
            break;
        }
        if (garageNamesMatch(name, "compulsory")) {
            mode = 1;
            break;
        }
        if (garageNamesMatch(name, "time_attack")) {
            mode = 2;
            break;
        }
        if (garageNamesMatch(name, "two_player_battle")) {
            mode = 3;
            break;
        }
        if (garageNamesMatch(name, "goodies")) {
            mode = 4;
            break;
        }
        if (garageNamesMatch(name, "load_guest_garage")) {
            mode = 5;
            break;
        }
        if (garageNamesMatch(name, "i_link_battle")) {
            mode = 6;
            break;
        }
    } while (0);
}

// Ends this console's countdown and starts the race on the linked ones.
void startLinkPlay() {
    linkFramesLeft = 0;
    currentPortMap()->sendStart();
}

void cancelSelectGame() {
    g_loggerRenderFlagA = 0;
    g_loggerRenderFlagB = 0;
}

void selectArcadeMode14() {
    getSession()->nextMode = 14;
}

void selectArcadeMode15() {
    getSession()->nextMode = 15;
}

PageEvent arcadePageEvents[13] = {
    PageEvent("cancel_select_game", cancelSelectGame),
    PageEvent("compulsory", selectMode),
    PageEvent("go_ending_easy", selectArcadeMode14),
    PageEvent("go_ending_normal", selectArcadeMode15),
    PageEvent("goodies", selectMode),
    PageEvent("i_link_battle", selectMode),
    PageEvent("i_link_live", startLinkPlay),
    PageEvent("i_link_play", startLinkPlay),
    PageEvent("load_guest_garage", selectMode),
    PageEvent("set_garage_car", selectGarageCar),
    PageEvent("single_race", selectMode),
    PageEvent("time_attack", selectMode),
    PageEvent("two_player_battle", selectMode),
};

extern const int arcadePageEventCount = 13;

} // namespace gt2k_menu
