#ifndef GT3_CORE_MENU_DRIVING_OPTIONS_H
#define GT3_CORE_MENU_DRIVING_OPTIONS_H

#include "gt3/edition.h"

namespace gt2k_menu {

struct OptionIndicator {
    char prefix[0xac];
    int visible;
};

struct DrivingIndicators {
    OptionIndicator *autoOff, *autoOn, *manualOff, *manualOn;
    OptionIndicator *driftOff, *driftOn, *racingOff, *racingOn;
};

class Object;

class DrivingOptions {
    char input[0x2e4];
    struct Page {
        char directory[0x1dc];
        const void *resources;
        char state[0xae4 - 0x1e0];
        int active;
        Object *roots[2];
        const void *getResources() const { return resources; }
        Object *root() const { return roots[active]; }
    } page;
    char setup[0x392c - 0x2e4 - sizeof(Page)];
    int firstHandling;
    char firstSetup[0x14];
    int firstTransmission;
    char playerGap[0x7c];
    int secondHandling;
    char secondSetup[0x14];
    int secondTransmission;
#if !GT3_DUAL_MPEG_RPC
    char menuState[0x11c];
#else
    char menuState[0x13c];
#endif
    DrivingIndicators first;
    char indicatorGap[0x44];
    DrivingIndicators second;

public:
    void openTransmission(int player);
    void openHandling(int player);
    void closeTransmission(int player);
    void closeHandling(int player);
    void updateTransmission();
    void updateHandling();
    void updateTransmission(int player);
    void updateHandling(int player);
};

} // namespace gt2k_menu

#endif
