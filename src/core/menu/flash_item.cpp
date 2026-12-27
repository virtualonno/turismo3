#include "core/menu/operator_base.h"
#include "core/menu/operator_list.h"
#include "core/menu/flash_item.h"

namespace gt2k_menu {

FlashItem::FlashItem(const void *data, const void *arg)
    : Item(data, arg) {
    m_flashWidth = 520.0f;
    m_flashPhase = 0.0f;
    m_flashStep = 16.0f;
}

void FlashItem::onUpdate() {
    Item::onUpdate();
    m_flashPhase += 8.0f;
    if (240.0f < m_flashPhase) {
        m_flashPhase = 0.0f;
    }
}

void FlashItem::onDraw() {
    Item::onDraw();
}

FlashItem *createFlashItem(const void *unused, const void *arg, const void *unused2, const void *data) {
    FlashItem *item = new FlashItem(data, arg);
    return item;
}

} // namespace gt2k_menu
