#ifndef GT3_CORE_RACE_RACE_MENU_PAGE_H
#define GT3_CORE_RACE_RACE_MENU_PAGE_H

#include "core/menu/control_base.h"
#include "core/menu/menu_color.h"
#include "core/menu/page_resources.h"
#include "game/RaceMenuLayer.h"

namespace gt2k_menu {

// The part of a menu item that holds the colour of each of its four corners.
struct ColorTarget {
    unsigned char itemHeader[0x40];
    MenuColor colors[4];
};

void fillColors(const MenuColor *src, ColorTarget *dst);

} // namespace gt2k_menu

inline RaceMenuLayer::RaceMenuLayer() : layer(0), enabled(1) {}

struct RaceMenuPage {
    gt2k_menu::PageResources resources;

    RaceMenuPage();
};

struct RaceMenuPageWave4 {
    gt2k_menu::MenuControl control;
    gt2k_menu::PageResources resources;
    int loaded;

    RaceMenuPageWave4();
    ~RaceMenuPageWave4();
    int loadPage(const char *path, const char *page);
    void releaseResources();
};

#endif
