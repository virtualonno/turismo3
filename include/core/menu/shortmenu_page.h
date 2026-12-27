#ifndef GT3_CORE_MENU_SHORTMENU_PAGE_H
#define GT3_CORE_MENU_SHORTMENU_PAGE_H

#include "core/menu/page_control.h"

#ifdef __GNUG__
#pragma interface
#endif

namespace gt2k_menu {

/* The parts of a render that the short menu and GT mode wrap in calls of their own. */
struct ShortmenuRenderOps {
    void init();
    void step();
};

struct GtmodeRenderOps {
    void init();
    void step();
    void flush();
    void bind(int arg);
};

/* The parts of the menu over a paused race that its caller runs around the menu itself: the pages
   are loaded into the heap the race lends it. */
struct ShortmenuControlOps : ShortmenuPage {
    void allocHeap(void *memory, int size);
};

struct ShortmenuPageOps : ShortmenuPage {
    void releasePage();
    void finish();
};

/* The same for the menu over a license test. */
struct ShortmenuLicensePageOps : ShortmenuPage {
    void allocHeap(void *memory, int size);
    void releasePage();
};

} // namespace gt2k_menu

#endif
