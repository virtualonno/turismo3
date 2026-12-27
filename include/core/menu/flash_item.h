#ifndef GT3_CORE_MENU_FLASH_ITEM_H
#define GT3_CORE_MENU_FLASH_ITEM_H

#include "core/menu/object.h"

namespace gt2k_menu {

class FlashItem : public Item {
protected:
    float m_flashWidth;
    float m_flashPhase;
    float m_flashStep;

public:
    FlashItem(const void *data, const void *arg);
    virtual void onUpdate();
    virtual void onDraw();

    static FlashItem *create(int a0, const void *arg, int a2, const void *data);
};

} // namespace gt2k_menu

#endif
