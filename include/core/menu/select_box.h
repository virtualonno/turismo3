#ifndef GT3_CORE_MENU_SELECT_BOX_H
#define GT3_CORE_MENU_SELECT_BOX_H

#include "core/menu/menu_color.h"
#include "core/menu/menu_spring.h"
#include "core/menu/object.h"
#include "core/menu/smart_index.h"

namespace gt2k_menu {

struct BoxVertex {
    float x, y, z;
};

class SelectBox : public Item {
public:
    SmartIndexT<int> *m_index;
    unsigned int m_itemColors[64];
    MenuSpring m_scroll;
    float m_gap;
    Item m_arrowUp;
    Item m_arrowDown;
    int m_locked;
    int m_hideUp;
    int m_hideDown;

    SelectBox(const char *name, SmartIndexT<int> *index, const unsigned int *colors, const void *res);
    virtual void onUpdate();
    virtual void onDraw();

    void corners(BoxVertex *vertices, float x, float y) const;
    void border(BoxVertex *vertices, float x, float y) const;
};

} // namespace gt2k_menu

#endif
