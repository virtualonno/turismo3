#include "core/menu/button.h"
#include "core/system/virtual_slot.h"
#include "core/menu/operator_base.h"
#include "core/menu/operator_list.h"
#include "core/menu/button_list_types.h"
#include "core/menu/smart_index_double_range.h"
#include "core/menu/menu_vtable_slots.h"

extern "C" {
void destroyArrowItemBase(void *obj, int flags) __asm__("_$_Q29gt2k_menu4Item");
void deleteArrowObject(void *ptr) __asm__("__dl__Q29gt2k_menu6ObjectPv");
void *menuItemTypeFn(void) __asm__("__tfQ29gt2k_menu4Item");
extern int __tiQ29gt2k_menu4Item[3];
}

namespace gt2k_menu {

struct ArrowList {
    unsigned char state[208];
    struct Range {
        int value, min, max, clamp;
        bool atEnd() const { return clamp == 1 && value + 1 >= max; }
        bool atStart() const { return clamp == 1 && value <= min; }
    } range;
};

Arrow::Arrow(int side, ArrowList *owner, const void *data, const void *page)
    : Item(data, page), direction(side), list(owner) {}

void Arrow::onUpdate() {
    Item::onUpdate();
    const ArrowList::Range &range = list->range;
    if (direction == 0 && range.atEnd())
        m_visible = 0;
    else if (direction == 1 && range.atStart())
        m_visible = 0;
    else
        m_visible = 1;
}

} // namespace gt2k_menu

__asm__(".comm __tiQ29gt2k_menu5Arrow,12,8");

extern "C" {
extern int __tiQ29gt2k_menu5Arrow[3];

void slot___tfQ29gt2k_menu5Arrow() __asm__("__tfQ29gt2k_menu5Arrow");
void slot__$_Q29gt2k_menu5Arrow() __asm__("_$_Q29gt2k_menu5Arrow");
void slot_onUpdate__Q29gt2k_menu5Arrow() __asm__("onUpdate__Q29gt2k_menu5Arrow");
void slot_startItemScript__9gt2k_menuPQ29gt2k_menu4ItemPCv()
    __asm__("startItemScript__9gt2k_menuPQ29gt2k_menu4ItemPCv");
}

extern const VirtualSlot arrowVtable[9] __asm__("_vt$Q29gt2k_menu5Arrow");
const VirtualSlot arrowVtable[9] __attribute__((aligned(8))) = {
    VIRTUAL_SLOT(__tfQ29gt2k_menu5Arrow),
    VIRTUAL_SLOT(_$_Q29gt2k_menu5Arrow),
    VIRTUAL_SLOT(onUpdate__Q29gt2k_menu5Arrow),
    VIRTUAL_SLOT(onDraw__Q29gt2k_menu4Item),
    VIRTUAL_SLOT(onEvent__Q29gt2k_menu6Object),
    VIRTUAL_SLOT(startItemScript__9gt2k_menuPQ29gt2k_menu4ItemPCv),
    VIRTUAL_SLOT(onScaleHook__Q29gt2k_menu5Image),
    VIRTUAL_SLOT(onStartHook__Q29gt2k_menu10Transitive),
    VIRTUAL_SLOT(onEndHook__Q29gt2k_menu10Transitive),
};

extern "C" {
void *arrowTypeFn(void) __asm__("__tfQ29gt2k_menu5Arrow");
void *arrowTypeFn(void) {
    if (!__tiQ29gt2k_menu5Arrow[0]) {
        menuItemTypeFn();
        __rtti_si(__tiQ29gt2k_menu5Arrow, "Q29gt2k_menu5Arrow", __tiQ29gt2k_menu4Item);
    }
    return __tiQ29gt2k_menu5Arrow;
}

void destroyArrow(void *arrow, int flags) __asm__("_$_Q29gt2k_menu5Arrow");
void destroyArrow(void *arrow, int flags) {
    destroyArrowItemBase(arrow, 0);
    if (flags & 1) {
        deleteArrowObject(arrow);
    }
}
}
