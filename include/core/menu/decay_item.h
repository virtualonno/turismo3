#ifndef GT3_CORE_MENU_DECAY_ITEM_H
#define GT3_CORE_MENU_DECAY_ITEM_H

#include "core/menu/object.h"

namespace gt2k_menu {

class ItemText : public Item {
public:
    virtual ~ItemText() {}
};

} // namespace gt2k_menu

#include "core/menu/button_list_types.h"

namespace gt2k_menu {

struct EventPanelFadeData;
extern const EventPanelFadeData eventPanelFadeAnimation;
extern "C" void startTransitiveScript(void *item, const void *animation);

class DecayItem : public Item {
public:
    DecayItem(const void *data, const void *arg) : Item(data, arg) {}
    virtual void onScript(int) __asm__("startEventPanelFade__9gt2k_menuPv");
};

inline void DecayItem::onScript(int) {
    startTransitiveScript(this, &eventPanelFadeAnimation);
}

} // namespace gt2k_menu

#endif
