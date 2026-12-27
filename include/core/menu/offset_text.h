#ifndef GT3_CORE_MENU_OFFSET_TEXT_H
#define GT3_CORE_MENU_OFFSET_TEXT_H

#include "core/menu/item_state.h"
#include "core/menu/object.h"

namespace gt2k_menu {

/* An item that is drawn once for every row of a list, at its own offset from the row. */
struct OffsetText {
    Item item;
    float x, y;

    OffsetText() : item(0, 0) {}
    void setResource(const char *name, const PageResources *resources) {
        reinterpret_cast<ItemState *>(&item)->setResourceByName(name, resources);
    }
    // The compiler passes the floats in registers of their own, so the recorded name, which has the
    // text first, fits this order as well; the callers show that the text is worked out last.
    void drawAt(float dx, float dy, const char *text) __asm__("drawAt__Q29gt2k_menu10OffsetTextPCcff");
};

struct RecordsButtonPosition : OffsetText {
    // Turns the place the page gives the item into its offset from a row's center.
    void setOrigin(float left, float top);
};

} // namespace gt2k_menu

#endif
