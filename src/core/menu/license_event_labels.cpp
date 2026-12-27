#include "event_button_mark.h"
#include "core/menu/label_color.h"
#include "core/system/virtual_slot.h"
#include "core/menu/operator_base.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#include "core/menu/operator_list.h"
#include "core/menu/button_list_types.h"
#include "core/menu/smart_index_double_range.h"
#include "core/menu/event_hider.h"

namespace gt2k_menu {

struct EventButtonList {
    unsigned char objectData[0x1c];
    const VirtualSlot *vtable;
    EventEntry *selection() {
        const VirtualSlot &slot = vtable[9];
        return reinterpret_cast<EventEntry *(*)(void *)>(slot.function)(
            reinterpret_cast<char *>(this) + slot.adjust);
    }
    char page[0x90];
    pList buttons;
};

static inline void setButtonColor(Item *label, unsigned color) {
    *reinterpret_cast<LabelColor *>(label->m_colors[0]) = LabelColor(color);
    *reinterpret_cast<LabelColor *>(label->m_colors[1]) = LabelColor(color);
    *reinterpret_cast<LabelColor *>(label->m_colors[2]) = LabelColor(color);
    *reinterpret_cast<LabelColor *>(label->m_colors[3]) = LabelColor(color);
}

struct EventIterator {
    pCell *cell;
    pList *list;
    EventIterator(pList *buttons) : cell(buttons->headLink()), list(buttons) {}
    EventEntry *next() {
        pCell *current = cell;
        cell = current ? current->nextLink() : 0;
        return static_cast<EventEntry *>(current);
    }
};

EventHider::EventHider(int data, int texture, ButtonList *list, int (*unlocked)(const char *))
    : Item(data, texture), m_buttons(reinterpret_cast<EventButtonList *>(list)), m_unlocked(unlocked) {}

void EventHider::onDraw() {
    EventEntry *selected = m_buttons->selection();
    EventIterator it(&m_buttons->buttons);
    EventEntry *button;
    while ((button = it.next()) != 0) {
        if (!m_unlocked(button->course)) {
            m_posX.setPosition(button->x);
            m_posY.setPosition(button->y);
            if (button == selected)
                setButtonColor(this, 0x80808080);
            else
                setButtonColor(this, 0x80404040);
            Item::onDraw();
        }
    }
}

} // namespace gt2k_menu
