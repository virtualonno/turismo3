#ifndef GT3_CORE_MENU_STEERING_ITEM_H
#define GT3_CORE_MENU_STEERING_ITEM_H

#include "core/menu/object.h"

#ifdef __GNUG__
#pragma interface
#endif

namespace gt2k_menu {

/* An item that shows the named picture inside a rectangle taken from the page. */
class SteeringItem : public Item {
public:
    SteeringItem(const char *name, void *resources, void *rect);
};

} // namespace gt2k_menu

#endif
