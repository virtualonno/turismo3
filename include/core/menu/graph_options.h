#ifndef GT3_CORE_MENU_GRAPH_OPTIONS_H
#define GT3_CORE_MENU_GRAPH_OPTIONS_H

namespace gt2k_menu {

/* What the data logger graph draws: each trace, and which of the two laps. */
struct GraphOptions {
    int throttle, brake, gear, speed;
    int tracks[2];
};
extern "C" GraphOptions *loggerDisplayOptions();

} // namespace gt2k_menu

#endif
