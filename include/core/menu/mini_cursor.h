#ifndef GT3_CORE_MENU_MINI_CURSOR_H
#define GT3_CORE_MENU_MINI_CURSOR_H

#include "core/menu/menu_spring.h"
#include "core/menu/object.h"
#include "core/menu/smart_index.h"

namespace gt2k_menu {

class MiniCursor : public Item {
protected:
    SmartIndexT<int> *m_index;  // +0x100
    MenuSpring m_scroll;        // +0x104
    float m_spacing;            // +0x110
    float m_extent;             // +0x114
    float m_itemStride;         // +0x118
    int m_lastIndex;            // +0x11c
    float m_blink;              // +0x120
    int m_slotCount;            // +0x124
    Item **m_bars;              // +0x128
    Item *m_cursorBar;          // +0x12c
    Item *m_markBar;            // +0x130
    void **m_slotValues;        // +0x134

public:
    MiniCursor(int data, SmartIndexT<int> *index);
    virtual ~MiniCursor();

    void setBar(int slot, const void *def, const void *res);
    void setSlotValue(int slot, unsigned int value);
    float totalExtent() const;
    float cursorOffset() const;
    float remainingExtent() const;
    void onUpdate();
    void onDraw();
};

} // namespace gt2k_menu

#endif
