#ifndef CORE_MENU_LOGGER_GRAPH_CONTROLS_H
#define CORE_MENU_LOGGER_GRAPH_CONTROLS_H

namespace gt2k_menu {

struct SectorList;
struct ReplayPanel;
struct GraphPanel;

// The logger's root window as its set-up and its reset see it: the LoggerRoot of music_logger_widgets.h.
struct LoggerGraphControls {
    char window[484];
    int selection, owner;
    SectorList *sectors;
    ReplayPanel *replay;
    GraphPanel *graph;
    void initialize();
    void reset();
};

} // namespace gt2k_menu

#endif
