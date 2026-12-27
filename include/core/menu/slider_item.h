#ifndef GT3_CORE_MENU_SLIDER_ITEM_H
#define GT3_CORE_MENU_SLIDER_ITEM_H

#include "core/menu/object.h"
#include "core/menu/page_resources.h"

namespace gt2k_menu {

struct ItemDef;
struct ItemTextureArg;

// A bar with a thumb that only shows a value. The range and the value come from a callback.
class SliderItem : public Item {
    void (*m_getRange)(void *, int *, int *, int *);
    void *m_param;
    Item m_pinch;

public:
    SliderItem(int getRange, int param, const PageResources *res, const ItemDef *def, const ItemTextureArg *tex);
    virtual void onDraw();
};

} // namespace gt2k_menu

#endif
