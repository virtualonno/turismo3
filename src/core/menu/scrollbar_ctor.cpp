#include "core/menu/operator_base.h"
#include "core/menu/operator_list.h"
#include "core/menu/car_goods_button_list.h"
#include "core/graphics/pgl.h"
#include "core/menu/item_state.h"
#include "core/menu/object.h"
#include "core/menu/page_resources.h"
#include "core/menu/plist.h"

extern void drawLinkBackdrop(float x, float y, float width, float height);

namespace gt2k_menu {

class ScrollBar : public Item {
    ButtonList *m_list;
    const ItemDef *m_pinchDef;
    Item m_pinch;

public:
    ScrollBar(int a, const PageResources *res, const ItemDef *def, const ItemTextureArg *tex);
    virtual void onDraw();
};

ScrollBar::ScrollBar(int a, const PageResources *res, const ItemDef *def, const ItemTextureArg *tex)
    : Item(reinterpret_cast<int>(def), reinterpret_cast<int>(tex)), m_list(reinterpret_cast<ButtonList *>(a)), m_pinch(0, 0) {
    m_pinchDef = reinterpret_cast<const ItemDef *>(res->hiddenChild("pinch"));
    if (m_pinchDef) {
        const ItemTextureArg *pinchTex = findPageItemResourceTexture__FUiUi(res, m_pinchDef);
        reinterpret_cast<ItemState *>(&m_pinch)->setResource(m_pinchDef, pinchTex);
    }
}

void ScrollBar::onDraw() {
    float total = !m_list->m_horizontal ? m_list->totalHeight() : m_list->totalWidth();
    if (total <= 0.0f || total <= (!m_list->m_horizontal ? m_scaleY : m_scaleX))
        return;
    Item::onDraw();
    float ratio;
    // Holds the list's scroll distance until the thumb is placed.
    float y;
    if (!m_list->m_horizontal) {
        ratio = m_scaleY / total;
        y = m_list->m_posY.position;
        y += m_list->ButtonList::scrollDelta();
        y = -y;
    } else {
        ratio = m_scaleX / total;
        y = m_list->m_posX.position;
        y += m_list->ButtonList::scrollDelta();
        y = -y;
    }
    float shift = y * ratio;
    float size;
    if (!m_list->m_horizontal)
        size = m_list->m_scaleY;
    else
        size = m_list->m_scaleX;
    size *= ratio;
    float x, w, h;
    if (!m_list->m_horizontal) {
        x = m_posX.position;
        y = m_posY.position - m_scaleY * 0.5f + size * 0.5f + shift;
        w = m_scaleX;
        h = size;
    } else {
        x = m_posX.position - m_scaleX * 0.5f + size * 0.5f + shift;
        y = m_posY.position;
        w = size;
        h = m_scaleY;
    }
    if (m_pinchDef) {
        Item *pinch = &m_pinch;
        pinch->m_posX.setPosition(x);
        pinch->m_posY.setPosition(y);
        pinch->m_scaleX = w;
        pinch->m_scaleY = h;
        pinch->Item::onDraw();
    } else {
        pglColor(0x80ff00ff);
        drawLinkBackdrop(x, y, w + 1.0f, h + 1.0f);
    }
}

struct ScrollBarListView {
    unsigned char pad00[0xb0];
    pList buttons;
};

ScrollBar *createScrollBar(void *owner, const PageResources *res, int, const ItemDef *def, ScrollBarListView *(*getList)(void *)) {
    const ItemTextureArg *tex = findPageItemResourceTexture__FUiUi(res, def);
    ScrollBarListView *list = getList(owner);
    if (!list || list->buttons.size() <= 0) {
        return 0;
    }
    ScrollBar *bar = new ScrollBar(reinterpret_cast<int>(list), res, def, tex);
    return bar;
}

} // namespace gt2k_menu
