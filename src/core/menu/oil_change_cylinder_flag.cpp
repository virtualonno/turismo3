#include "core/menu/operator_base.h"
#include "core/menu/smart_index_double_range.h"
#include "core/garage/tuning_garage.h"
#include "core/menu/gtmode_control.h"
#include "core/menu/object.h"
#include "core/menu/oil_change_cylinder.h"
#include "core/system/video_mode.h"
#include "core/system/virtual_slot.h"
#include "core/menu/operator_list.h"
#include "core/menu/menu_vtable_slots.h"

void playMenuSe(int soundId);

extern "C" {
void *rtti_tf_Item() __asm__("__tfQ29gt2k_menu4Item");
extern int rtti_ti_Item[3] __asm__("__tiQ29gt2k_menu4Item");
}

namespace gt2k_menu {

class PageManagerOps;
extern "C" void resetReplayOwner(PageManagerOps *, int);

TwoChildItem::TwoChildItem(PageManagerOps *page, float initialDirt, const void *data,
                           const void *resources)
    : Item(data, resources), owner(page), dirt(initialDirt), level(1.0f),
      active(0), state(0), delay(0) {
    dirty = new Item("dirty", resources);
    clean = new Item("clean", resources);
    surface = new Item("dirty", resources);
}

TwoChildItem::~TwoChildItem() {
    delete dirty;
    delete clean;
}

struct OilChangeCylinderFlags {
    unsigned char pad0[0x118];
    int active;

    void activate();
};

void OilChangeCylinderFlags::activate() {
    active = 1;
}

struct OilColor {
    float r, g, b, a;
    OilColor() : r(0.502f), g(0.502f), b(0.502f), a(0.502f) {}
    OilColor(const OilColor &c) : r(c.r), g(c.g), b(c.b), a(c.a) {}
    OilColor &operator=(const OilColor &c) { r = c.r; g = c.g; b = c.b; a = c.a; return *this; }
};

static inline OilColor blend(const float *from, const float *to, float amount) {
    OilColor color;
    color.r = from[0] * (1.0f - amount) + to[0] * amount;
    color.g = from[1] * (1.0f - amount) + to[1] * amount;
    color.b = from[2] * (1.0f - amount) + to[2] * amount;
    color.a = from[3] * (1.0f - amount) + to[3] * amount;
    return color;
}

void TwoChildItem::onUpdate() {
    const int pause = VideoFrameRate;
    Item::onUpdate();
    surface->onUpdate();
    switch (state) {
    case 0:
        if (active) {
            ++state;
            delay = pause;
        }
        break;
    case 1:
        if (--delay < 0) {
            ++state;
            playMenuSe(6);
        }
        break;
    case 2:
        level -= 0.01f;
        if (level < 0.0f) {
            level = 0.0f;
            delay = pause;
            ++state;
        }
        break;
    case 3:
        if (--delay < 0) {
            dirt = 0.0f;
            ++state;
            playMenuSe(6);
        }
        break;
    case 4:
        level += 0.01f;
        if (level > 1.0f) {
            level = 1.0f;
            ++state;
            resetReplayOwner(owner, 0);
        }
        break;
    case 5:
        active = 0;
        state = 0;
        break;
    }
}

void TwoChildItem::onDraw() {
    for (int i = 0; i < 4; ++i)
        *reinterpret_cast<OilColor *>(surface->m_colors[i]) = blend(clean->m_colors[i], dirty->m_colors[i], dirt);
    float height = dirty->m_scaleY * level;
    surface->m_posY.setPosition(dirty->m_posY.getPosition() + dirty->m_scaleY * 0.5f - height * 0.5f);
    surface->m_scaleY = height;
    surface->onDraw();
    Item::onDraw();
}

} // namespace gt2k_menu

__asm__(".comm __tiQ29gt2k_menu17OilChangeCylinder,12,8");

extern "C" {
extern int rtti_ti_OilChangeCylinder[3] __asm__("__tiQ29gt2k_menu17OilChangeCylinder");
void *rtti_tf_OilChangeCylinder() __asm__("__tfQ29gt2k_menu17OilChangeCylinder");
void slot___tfQ29gt2k_menu17OilChangeCylinder() __asm__("__tfQ29gt2k_menu17OilChangeCylinder");
void slot__$_Q29gt2k_menu12TwoChildItem() __asm__("_$_Q29gt2k_menu12TwoChildItem");
void slot_updateCylinder__Q29gt2k_menu12TwoChildItem() __asm__("updateCylinder__Q29gt2k_menu12TwoChildItem");
void slot_onDraw__Q29gt2k_menu12TwoChildItem() __asm__("onDraw__Q29gt2k_menu12TwoChildItem");
void slot_startItemScript__9gt2k_menuPQ29gt2k_menu4ItemPCv()
    __asm__("startItemScript__9gt2k_menuPQ29gt2k_menu4ItemPCv");
}

extern const VirtualSlot oilChangeCylinderVtable[9] __asm__("_vt$Q29gt2k_menu12TwoChildItem");
const VirtualSlot oilChangeCylinderVtable[9] __attribute__((aligned(8))) = {
    VIRTUAL_SLOT(__tfQ29gt2k_menu17OilChangeCylinder),
    VIRTUAL_SLOT(_$_Q29gt2k_menu12TwoChildItem),
    VIRTUAL_SLOT(updateCylinder__Q29gt2k_menu12TwoChildItem),
    VIRTUAL_SLOT(onDraw__Q29gt2k_menu12TwoChildItem),
    VIRTUAL_SLOT(onEvent__Q29gt2k_menu6Object),
    VIRTUAL_SLOT(startItemScript__9gt2k_menuPQ29gt2k_menu4ItemPCv),
    VIRTUAL_SLOT(onScaleHook__Q29gt2k_menu5Image),
    VIRTUAL_SLOT(onStartHook__Q29gt2k_menu10Transitive),
    VIRTUAL_SLOT(onEndHook__Q29gt2k_menu10Transitive),
};

extern "C" void *rtti_tf_OilChangeCylinder() {
    if (!rtti_ti_OilChangeCylinder[0]) {
        rtti_tf_Item();
        __rtti_si(rtti_ti_OilChangeCylinder, "Q29gt2k_menu17OilChangeCylinder", rtti_ti_Item);
    }
    return rtti_ti_OilChangeCylinder;
}
