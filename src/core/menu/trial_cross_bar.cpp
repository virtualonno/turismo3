#define TRIAL_CROSS_BAR_SUPPRESS_VTABLE
#include "gt3/compiler.h"
#include "core/hud/hud_texture.h"
#include "core/menu/object.h"
#include "core/menu/page_layout.h"
#include "core/menu/scroll_arrows.h"
#include "core/menu/trial_cross_bar.h"
#include "core/system/virtual_slot.h"
#include "core/menu/operator_base.h"
#include "core/menu/operator_list.h"
#include "core/menu/menu_vtable_slots.h"

namespace pdistd {
float fmodfWrap(float x, float y, bool positive);
}

extern "C" {
void packDrawableColors(gt2k_menu::Drawable *, unsigned int *);
void onDraw__Q29gt2k_menu8Drawable(gt2k_menu::Drawable *);
void destroyCrossItemBase(void *item, int flags) __asm__("_$_Q29gt2k_menu4Item");
void deleteCrossMenuObject(void *ptr) __asm__("__dl__Q29gt2k_menu6ObjectPv");
void *crossItemTypeFn(void) __asm__("__tfQ29gt2k_menu4Item");
extern int __tiQ29gt2k_menu4Item[3];
}

namespace gt2k_menu {

extern const float pageGap = 40.0f;

TrialCrossBar::TrialCrossBar(int mode)
    : Item(0, 0),
      m_mode(mode),
      m_originX(0.0f),
      m_originY(0.0f),
      m_periodX(0.0f),
      m_periodY(0.0f) {}

void TrialCrossBar::drawBars() {
    unsigned int *colors = reinterpret_cast<unsigned int *>(allocateHudVertices(1));
    packDrawableColors(this, colors);
    float x = pdistd::fmodfWrap(m_posX.position + pageGap * 0.5f, 640.0f + pageGap, true) - pageGap * 0.5f;
    float y = pdistd::fmodfWrap(m_posY.position + pageGap * 0.5f, 448.0f + pageGap, true) - pageGap * 0.5f;
    if (y + m_scaleY * 0.5f > 0.0f && y - m_scaleY * 0.5f < 448.0f) {
        float *v = allocateHudVertices(3);
        v[0] = 0.0f;
        v[1] = y - m_scaleY * 0.5f;
        v[2] = 0.0f;
        v[3] = 640.0f;
        v[4] = y - m_scaleY * 0.5f;
        v[5] = 0.0f;
        v[6] = 0.0f;
        v[7] = y + m_scaleY * 0.5f;
        v[8] = 0.0f;
        v[9] = 640.0f;
        v[10] = y + m_scaleY * 0.5f;
        v[11] = 0.0f;
        submitHudStrip(v, 0, colors, 0, 4);
    }
    if (x + m_scaleX * 0.5f > 0.0f && x - m_scaleX * 0.5f < 640.0f) {
        if (y - m_scaleY * 0.5f > 0.0f) {
            float *v = allocateHudVertices(3);
            v[0] = x - m_scaleX * 0.5f;
            v[1] = 0.0f;
            v[2] = 0.0f;
            v[3] = x + m_scaleX * 0.5f;
            v[4] = 0.0f;
            v[5] = 0.0f;
            v[6] = x - m_scaleX * 0.5f;
            v[7] = y - m_scaleY * 0.5f;
            v[8] = 0.0f;
            v[9] = x + m_scaleX * 0.5f;
            v[10] = y - m_scaleY * 0.5f;
            v[11] = 0.0f;
            submitHudStrip(v, 0, colors, 0, 4);
        }
        if (y + m_scaleY * 0.5f < 448.0f) {
            float *v = allocateHudVertices(3);
            v[0] = x - m_scaleX * 0.5f;
            v[1] = y + m_scaleY * 0.5f;
            v[2] = 0.0f;
            v[3] = x + m_scaleX * 0.5f;
            v[4] = y + m_scaleY * 0.5f;
            v[5] = 0.0f;
            v[6] = x - m_scaleX * 0.5f;
            v[7] = 448.0f;
            v[8] = 0.0f;
            v[9] = x + m_scaleX * 0.5f;
            v[10] = 448.0f;
            v[11] = 0.0f;
            submitHudStrip(v, 0, colors, 0, 4);
        }
    }
}

void TrialCrossBar::drawCorners() {
    unsigned int *colors = reinterpret_cast<unsigned int *>(allocateHudVertices(1));
    packDrawableColors(this, colors);
    float x = pdistd::fmodfWrap(m_posX.position + pageGap * 0.5f, 640.0f + pageGap, true) - pageGap * 0.5f;
    float y = pdistd::fmodfWrap(m_posY.position + pageGap * 0.5f, 448.0f + pageGap, true) - pageGap * 0.5f;
    if (y - m_scaleY * 0.5f > 0.0f) {
        if (x - m_scaleX * 0.5f > 0.0f) {
            float *v = allocateHudVertices(3);
            v[0] = 0.0f;
            v[1] = 0.0f;
            v[2] = 0.0f;
            v[3] = x - m_scaleX * 0.5f;
            v[4] = 0.0f;
            v[5] = 0.0f;
            v[6] = 0.0f;
            v[7] = y - m_scaleY * 0.5f;
            v[8] = 0.0f;
            v[9] = x - m_scaleX * 0.5f;
            v[10] = y - m_scaleY * 0.5f;
            v[11] = 0.0f;
            submitHudStrip(v, 0, colors, 0, 4);
        }
        if (x + m_scaleX * 0.5f < 640.0f) {
            float *v = allocateHudVertices(3);
            v[0] = x + m_scaleX * 0.5f;
            v[1] = 0.0f;
            v[2] = 0.0f;
            v[3] = 640.0f;
            v[4] = 0.0f;
            v[5] = 0.0f;
            v[6] = x + m_scaleX * 0.5f;
            v[7] = y - m_scaleY * 0.5f;
            v[8] = 0.0f;
            v[9] = 640.0f;
            v[10] = y - m_scaleY * 0.5f;
            v[11] = 0.0f;
            submitHudStrip(v, 0, colors, 0, 4);
        }
    }
    if (y + m_scaleY * 0.5f < 448.0f) {
        if (x - m_scaleX * 0.5f > 0.0f) {
            float *v = allocateHudVertices(3);
            v[0] = 0.0f;
            v[1] = y + m_scaleY * 0.5f;
            v[2] = 0.0f;
            v[3] = x - m_scaleX * 0.5f;
            v[4] = y + m_scaleY * 0.5f;
            v[5] = 0.0f;
            v[6] = 0.0f;
            v[7] = 448.0f;
            v[8] = 0.0f;
            v[9] = x - m_scaleX * 0.5f;
            v[10] = 448.0f;
            v[11] = 0.0f;
            submitHudStrip(v, 0, colors, 0, 4);
        }
        if (x + m_scaleX * 0.5f < 640.0f) {
            float *v = allocateHudVertices(3);
            v[0] = x + m_scaleX * 0.5f;
            v[1] = y + m_scaleY * 0.5f;
            v[2] = 0.0f;
            v[3] = 640.0f;
            v[4] = y + m_scaleY * 0.5f;
            v[5] = 0.0f;
            v[6] = x + m_scaleX * 0.5f;
            v[7] = 448.0f;
            v[8] = 0.0f;
            v[9] = 640.0f;
            v[10] = 448.0f;
            v[11] = 0.0f;
            submitHudStrip(v, 0, colors, 0, 4);
        }
    }
}

void shiftScrollTarget(ScrollTarget *target, int page) {
    float step = 640.0f + pageGap;
    float wrapped = pdistd::fmodfWrap(target->x, step, true);
    target->x = static_cast<float>(-page) * step + wrapped;
}

void TrialCrossBar::shiftRow(int row) {
    float step = 448.0f + pageGap;
    float wrapped = pdistd::fmodfWrap(m_originX, step, true);
    m_originY = static_cast<float>(-row) * step + wrapped;
}

void jumpScrollTarget(ScrollTarget *target, int page) {
    shiftScrollTarget(target, page);
    reinterpret_cast<Transitive *>(target)->m_posX.setPosition(target->x);
}

void TrialCrossBar::jumpToRow(int row) {
    shiftRow(row);
    m_posY.setPosition(m_originY);
}

static inline void pullTowards(MenuSpring &axis, float target, float stiffness) {
    float distance = target - axis.getPosition();
    axis.force += distance * stiffness;
}

static inline void pullTowards(MenuSpring &axis, float target, float low, float high, float stiffness) {
    float distance = target - axis.getPosition();
    distance = pdistd::fmodfWrap(distance - low, high - low, true) + low;
    axis.force += distance * stiffness;
}

static inline void wrapPosition(MenuSpring &axis, float low, float high) {
    axis.position -= low;
    axis.position = pdistd::fmodfWrap(axis.position, high - low, true) + low;
}

// Each axis springs to its origin; a repeating axis takes the shorter way
// round and stays within half a period of the centre.
void TrialCrossBar::onUpdate() {
    Item::onUpdate();
    if (m_periodX != 0.0f)
        pullTowards(m_posX, m_originX, -m_periodX * 0.5f, m_periodX * 0.5f, 600.0f);
    else
        pullTowards(m_posX, m_originX, 600.0f);
    if (m_periodY != 0.0f)
        pullTowards(m_posY, m_originY, -m_periodY * 0.5f, m_periodY * 0.5f, 600.0f);
    else
        pullTowards(m_posY, m_originY, 600.0f);
    m_posX.step(30.0f);
    m_posY.step(30.0f);
    if (m_periodX != 0.0f)
        wrapPosition(m_posX, -m_periodX * 0.5f, m_periodX * 0.5f);
    if (m_periodY != 0.0f)
        wrapPosition(m_posY, -m_periodY * 0.5f, m_periodY * 0.5f);
}

void TrialCrossBar::onDraw() {
    if (!m_visible) return;
    onDraw__Q29gt2k_menu8Drawable(this);
    switch (m_mode) {
    case 0: drawBars(); break;
    case 1: drawCorners(); break;
    }
}

} // namespace gt2k_menu

void setCrossBarMaxY(unsigned int crossBar, float periodY) {
    reinterpret_cast<gt2k_menu::TrialCrossBar *>(crossBar)->m_periodY = periodY;
    return;
}

void setCrossBarMinY(unsigned int crossBar, float periodX) {
    reinterpret_cast<gt2k_menu::TrialCrossBar *>(crossBar)->m_periodX = periodX;
    return;
}

float crossBarScaleY(unsigned int crossBar) {
    return reinterpret_cast<const gt2k_menu::TrialCrossBar *>(crossBar)->m_originY;
}

float crossBarScaleX(unsigned int crossBar) {
    return reinterpret_cast<const gt2k_menu::TrialCrossBar *>(crossBar)->m_originX;
}

void setCrossBarScaleY(unsigned int crossBar, float originY) {
    reinterpret_cast<gt2k_menu::TrialCrossBar *>(crossBar)->m_originY = originY;
    return;
}

void setCrossBarScaleX(unsigned int crossBar, float originX) {
    reinterpret_cast<gt2k_menu::TrialCrossBar *>(crossBar)->m_originX = originX;
    return;
}

__asm__(".comm __tiQ29gt2k_menu5Cross,12,8");

extern "C" {
extern int __tiQ29gt2k_menu5Cross[3];
extern const char crossTypeName[];

void *crossTypeFn(void) __asm__("__tfQ29gt2k_menu5Cross");
void *crossTypeFn(void) {
    if (!__tiQ29gt2k_menu5Cross[0]) {
        crossItemTypeFn();
        __rtti_si(__tiQ29gt2k_menu5Cross, crossTypeName, __tiQ29gt2k_menu4Item);
    }
    return __tiQ29gt2k_menu5Cross;
}

void destroyTrialCrossBar(void *item, int flags) __asm__("_$_Q29gt2k_menu13TrialCrossBar");
void destroyTrialCrossBar(void *item, int flags) {
    destroyCrossItemBase(item, 0);
    if (flags & 1) {
        deleteCrossMenuObject(item);
    }
}

void slot___tfQ29gt2k_menu5Cross() __asm__("__tfQ29gt2k_menu5Cross");
void slot__$_Q29gt2k_menu13TrialCrossBar() __asm__("_$_Q29gt2k_menu13TrialCrossBar");
void slot_onUpdate__Q29gt2k_menu13TrialCrossBar() __asm__("onUpdate__Q29gt2k_menu13TrialCrossBar");
void slot_onDraw__Q29gt2k_menu13TrialCrossBar() __asm__("onDraw__Q29gt2k_menu13TrialCrossBar");
void slot_startItemScript__9gt2k_menuPQ29gt2k_menu4ItemPCv()
    __asm__("startItemScript__9gt2k_menuPQ29gt2k_menu4ItemPCv");
}

extern const VirtualSlot trialCrossBarVtable[9] __asm__("_vt$Q29gt2k_menu13TrialCrossBar");
const VirtualSlot trialCrossBarVtable[9] __attribute__((aligned(8))) = {
    VIRTUAL_SLOT(__tfQ29gt2k_menu5Cross),
    VIRTUAL_SLOT(_$_Q29gt2k_menu13TrialCrossBar),
    VIRTUAL_SLOT(onUpdate__Q29gt2k_menu13TrialCrossBar),
    VIRTUAL_SLOT(onDraw__Q29gt2k_menu13TrialCrossBar),
    VIRTUAL_SLOT(onEvent__Q29gt2k_menu6Object),
    VIRTUAL_SLOT(startItemScript__9gt2k_menuPQ29gt2k_menu4ItemPCv),
    VIRTUAL_SLOT(onScaleHook__Q29gt2k_menu5Image),
    VIRTUAL_SLOT(onStartHook__Q29gt2k_menu10Transitive),
    VIRTUAL_SLOT(onEndHook__Q29gt2k_menu10Transitive),
};

extern "C" const char crossTypeName[] = "Q29gt2k_menu5Cross";
