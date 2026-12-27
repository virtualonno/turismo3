#ifndef GT3_CORE_MENU_TRIAL_COLOR_PANELS_H
#define GT3_CORE_MENU_TRIAL_COLOR_PANELS_H

#include "gt3/edition.h"

namespace gt2k_menu {

// Colour swatches of the two car panels on the arcade setup page.
struct TrialColorPanels {
#if !GT3_DUAL_MPEG_RPC
    unsigned char reserved[15036];
#else
    unsigned char reserved[15068];
#endif
    void *first;
    unsigned char reservedFirst[104];
    void *second;
};

} // namespace gt2k_menu

#endif
