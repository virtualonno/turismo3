#ifndef GT3_MENU_EVENT_BUTTON_MARK_H
#define GT3_MENU_EVENT_BUTTON_MARK_H

#ifdef __GNUG__
#pragma interface
#endif

#include "core/menu/object.h"
#include "core/menu/plist.h"

namespace gt2k_menu {

struct EventEntry : Item, pCell {
    char navigation[12];
    const char *course;
    char layout[20];
    int selected;
    char scroll[36];
    float x, y;
};

} // namespace gt2k_menu

#endif
