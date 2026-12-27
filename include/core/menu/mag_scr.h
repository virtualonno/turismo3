#ifndef GT3_CORE_MENU_MAG_SCR_H
#define GT3_CORE_MENU_MAG_SCR_H

#include "core/menu/object.h"

#ifdef __GNUG__
#pragma interface
#endif

namespace gt2k_menu {

/* Magnifies what is drawn between it and its MagScrEnd; the world map is scrolled and zoomed with it. */
struct MagScrBegin : Object {
    float scale, centerX, centerY;
    MagScrBegin();
    virtual void onDraw();
    void setView(float zoom, float x, float y);
};

struct MagScrEnd : Object {
    MagScrEnd();
    virtual void onDraw();
};

} // namespace gt2k_menu

#endif
