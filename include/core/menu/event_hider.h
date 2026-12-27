#ifndef GT3_CORE_MENU_EVENT_HIDER_H
#define GT3_CORE_MENU_EVENT_HIDER_H

#include "core/menu/object.h"

namespace gt2k_menu {

struct ButtonList;
struct EventButtonList;

// Covers the button of every event whose course is still locked.
class EventHider : public Item {
    EventButtonList *m_buttons;
    int (*m_unlocked)(const char *);

public:
    EventHider(int data, int texture, ButtonList *list, int (*unlocked)(const char *));
    virtual void onDraw();
};

} // namespace gt2k_menu

#endif
