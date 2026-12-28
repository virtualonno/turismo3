#ifndef GT3_CORE_MENU_GTMODE_LISTS_H
#define GT3_CORE_MENU_GTMODE_LISTS_H

#include "core/menu/button.h"

namespace gt2k_menu {

struct GtModeLists {
    unsigned char prefix[3528];
    int current;
    unsigned char currentTail[8];
    ButtonList *lists[1];
};

struct RaceEntryRules {
    unsigned char prefix[411];
    unsigned char license;
    unsigned char licenseTail[54];
    unsigned char tires;
    unsigned char tiresTail[33];
    unsigned char tuning;
    unsigned char aspiration;
    unsigned char drivetrain;
};

struct LicenseLabels {
    const char *names[7];
};

} // namespace gt2k_menu

#endif
