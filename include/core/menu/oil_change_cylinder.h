#ifndef GT3_CORE_MENU_OIL_CHANGE_CYLINDER_H
#define GT3_CORE_MENU_OIL_CHANGE_CYLINDER_H

#include "core/menu/object.h"

// Units that only use the cylinder leave its table to the one that destroys it.
#if defined(__GNUG__) && !defined(OIL_CHANGE_CYLINDER_OWNER)
#pragma interface
#endif

namespace gt2k_menu {

struct PageManagerOps;

/* The measuring cylinder of the oil change page. It drains, then fills with clean oil. */
struct TwoChildItem : Item {
    PageManagerOps *owner;
    Item *dirty;
    Item *clean;
    Item *surface;
    float dirt;
    float level;
    int active;
    int state;
    int delay;

    TwoChildItem(PageManagerOps *page, float initialDirt, const void *data, const void *resources);
    virtual ~TwoChildItem();
    void activate() __asm__("activate__Q29gt2k_menu22OilChangeCylinderFlags");
    virtual void onUpdate() __asm__("updateCylinder__Q29gt2k_menu12TwoChildItem");
    virtual void onDraw();
};

} // namespace gt2k_menu

#endif
