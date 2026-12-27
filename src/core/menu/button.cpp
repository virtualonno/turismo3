#ifdef __GNUG__
#pragma implementation "button_deferred.h"
#endif
#include "core/menu/operator_base.h"
#include "core/menu/operator_list.h"
#include "core/hud/hud_texture.h"
#include "core/menu/anchored_quad.h"
#include "core/menu/button_dtor_hosts.h"
#include "core/menu/car_goods_button_list.h"
#include "core/menu/smart_index_double_range.h"
#include "core/menu/page_manager.h"
#include "core/menu/page_resources.h"
#include "core/menu/pointer.h"
#include "core/system/video_mode.h"
#include "gt3/compiler.h"
#include "button_deferred.h"

static const int animationFrames = VideoFrameRate / 2;

struct ButtonOverlay {
    unsigned char pad0[164];
    float alpha;
};

struct GarageButtonAnimation {
    unsigned char pad0[164];
    float alpha;
    unsigned char pad1[120];
    ButtonOverlay *overlay;
    unsigned char pad2[40];
    int busy;
};

struct CarGoodsVisibilityView {
    unsigned char pad_0[172];
    unsigned int field_ac;
};

namespace gt2k_menu {

extern void clipVertical(float y, float height);
extern void clipHorizontal(float x, float width);
extern void restoreClip();
extern int outsideClip(float x, float y, float width, float height);

struct ButtonLayout {
    unsigned char bounds[0x40];
    unsigned flags;
    unsigned char style[0x5c - 0x44];
    const void *alternate;

    int hasAlternate() const { return flags & 8; }
};

void Button::positionInList() {
    if (m_scrollable) {
        if (!m_horizontal) {
            m_posX.setPosition(0.0f);
            m_posY.setPosition(m_offset);
        } else {
            m_posX.setPosition(m_offset);
            m_posY.setPosition(0.0f);
        }
    }
}

Button::Button(ButtonList *owner, int horizontal, float offset, PageResources *resources,
               const void *page, const char *layout, int scrollable, int index)
    : Item(static_cast<const void *>(layout), resources),
      m_horizontal(MenuFlag(horizontal)), m_resources(resources), m_owner(owner), m_data(page),
      m_name(layout), m_focusItem(0), m_offset(offset), m_baseY(m_priority), m_index(index),
      m_selected(FlagOff), m_scrollable(MenuFlag(scrollable)), m_activeState(FlagOff), m_pendingFade(FlagOff),
      m_enableTest(0), m_enableContext(0), m_fade(0.5f), m_layoutReady(FlagOff),
      m_savedPosX(0), m_savedPosY(0), m_drawX(0), m_drawY(0) {
    const ButtonLayout *definition = reinterpret_cast<const ButtonLayout *>(m_name);
    if (definition->hasAlternate()) {
        const void *alternate = definition->alternate;
        m_focusItem = new Item(alternate, m_resources);
    }
    positionInList();
    // Later buttons sort just behind earlier ones on the same page.
    m_priority += static_cast<float>(m_resources->argument()) * 100.0f;
    m_priority += -static_cast<float>(m_index) * 0.001f;
}

Button::~Button() {
    if (m_focusItem) {
        Item *focus = m_focusItem;
        m_focusItem = 0;
        delete focus;
    }
}

} // namespace gt2k_menu

extern "C" void setButtonEnableTest(gt2k_menu::Button *btn, int (*callback)(void *, int), void *arg)
    __asm__("setEnableTest__Q29gt2k_menu6ButtonPFPvi_iPv");
extern "C" void setButtonEnableTest(gt2k_menu::Button *btn, int (*callback)(void *, int), void *arg) {
    btn->m_enableTest = callback;
    btn->m_enableContext = arg;
}

extern "C" int isButtonEnabled(const gt2k_menu::Button *btn)
    __asm__("isEnabled__CQ29gt2k_menu6Button");
extern "C" int isButtonEnabled(const gt2k_menu::Button *btn) {
    return btn->m_enableTest ? btn->m_enableTest(btn->m_enableContext, reinterpret_cast<int>(btn->m_data)) : 1;
}

namespace gt2k_menu {

const char *Button::name() const {
    return m_name;
}

void Button::setSelected(int selected) {
    if (selected) {
        if (!m_selected) {
            onSelect();
        }
    } else {
        if (m_selected) {
            onDeselect();
        }
    }
    m_selected = MenuFlag(selected);
    if (selected) {
        m_owner->setFocusGroup(m_owner, reinterpret_cast<const char *>(m_data) + 128);
        m_owner->setDisableGroup(m_owner, reinterpret_cast<const char *>(m_data) + 64);
    }
}

void Button::onUpdate() {
    if (m_focusItem)
        m_focusItem->onUpdate();
    Item::onUpdate();
    if (m_layoutReady) {
        m_fade = 0.25f;
    } else {
        switch (reinterpret_cast<const ButtonLayout *>(m_name)->flags & 0xf000) {
        case 0x1000:
            m_fade = 0.5f;
            break;
        case 0x2000:
            if (m_owner->m_animatesSelection) {
                if (m_selected) {
                    m_fade -= 1.0f / VideoFrameRate;
                    if (m_fade < 0.0f)
                        m_fade = 0.5f;
                } else {
                    m_fade = 0.5f;
                }
            } else {
                m_fade = 0.25f;
            }
            break;
        default:
            m_fade = 0.0f;
        }
    }
    if (m_scrollable) {
        float x, y;
        if (!m_horizontal) {
            x = m_owner->m_posX.position;
            y = m_owner->m_posY.position + m_owner->m_scrollY.position;
        } else {
            x = m_owner->m_posX.position + m_owner->m_scrollX.position;
            y = m_owner->m_posY.position;
        }
        m_drawX = m_posX.position + x;
        m_drawY = m_posY.position + y;
    } else {
        m_drawX = m_posX.position;
        m_drawY = m_posY.position;
    }
}

void Button::beginDraw() {
    positionInList();
    if (m_scrollable) {
        if (!m_horizontal)
            clipVertical(m_owner->m_posY.position, m_owner->m_scaleY);
        else
            clipHorizontal(m_owner->m_posX.position, m_owner->m_scaleX);
    }
    m_savedPosX = m_posX.getPosition();
    m_savedPosY = m_posY.getPosition();
    m_posX.setPosition(m_drawX);
    m_posY.setPosition(m_drawY);
    if (m_focusItem) {
        m_focusItem->m_posX.setPosition(m_posX.getPosition());
        m_focusItem->m_posY.setPosition(m_posY.getPosition());
    }
}

void Button::drawItem() {
    if (m_focusItem && m_selected) {
        m_focusItem->setDisabled(isButtonEnabled(this) ^ 1);
        m_focusItem->onDraw();
    } else {
        if (!m_owner->m_disableItem && !isButtonEnabled(this))
            setDisabled(1);
        Item::onDraw();
    }
}

void Button::drawOverlay() {
    if (m_selected) {
        if (!m_focusItem) {
            pglEnable(6);
            pglAlphaFunc(72, 1.0f);
            float *vertices = allocateHudVertices(3);
            buildAnchoredQuad(this, vertices, m_posX.position, m_posY.position, m_scaleX, m_scaleY);
            pglColor4f(m_fade, m_fade, m_fade, 1.0f);
            submitHudStrip(vertices, 0, 0, 0, 4);
        } else {
            if (!m_layoutReady) {
                if ((reinterpret_cast<const ButtonLayout *>(m_name)->flags & 0xf000) == 0x2000) {
                    float savedAlpha = m_alpha;
                    m_alpha = savedAlpha * (0.5f - m_fade) * 2.0f;
                    Item::onDraw();
                    m_alpha = savedAlpha;
                }
            } else {
                Item::onDraw();
            }
            if (reinterpret_cast<const ButtonLayout *>(m_name)->flags & 0xf000) {
                Item *focus = m_owner->m_focusItem;
                if (focus) {
                    focus->m_posX.setPosition(m_drawX);
                    focus->m_posY.setPosition(m_drawY);
                    focus->m_alpha = m_fade + 0.5f;
                    focus->onDraw();
                }
            }
        }
    }
    Item *disabled = m_owner->m_disableItem;
    if (disabled && !isButtonEnabled(this)) {
        disabled->m_posX.setPosition(m_drawX);
        disabled->m_posY.setPosition(m_drawY);
        disabled->m_scaleX = m_scaleX;
        disabled->m_scaleY = m_scaleY;
        disabled->onDraw();
    }
}

void Button::endDraw() {
    if (m_scrollable) {
        m_posX.setPosition(m_savedPosX);
        m_posY.setPosition(m_savedPosY);
        restoreClip();
    }
}

int Button::clipped() const {
    return outsideClip(m_posX.position, m_posY.position, m_scaleX, m_scaleY);
}

void Button::onDraw() {
    if (m_visible) {
        beginDraw();
        if (!clipped()) {
            drawItem();
            drawOverlay();
        }
        endDraw();
    }
}

} // namespace gt2k_menu

extern "C" void carGoodsButtonSlot9Noop(void) {
}

void setCarGoodsVisible(unsigned int param_0, unsigned int param_1) {
    reinterpret_cast<CarGoodsVisibilityView *>(param_0)->field_ac = param_1;
    return;
}

extern "C" void menuButtonBind(void) {
}

ee_u64 onCarGoodsPad(void) {
    return 1;
}

extern "C" void menuButtonCancel(void) {
}

extern "C" void menuButtonOnLeave(void) {
}

extern "C" void menuButtonActivate(void) {
}

namespace gt2k_menu {

void playButtonDecideEffect(Button *button) {
    int done;
    float x = button->m_drawX, y = button->m_drawY;
    float width = button->m_scaleX, height = button->m_scaleY;
    DecideEffect *effect = new DecideEffect(&done, x, y, width, height);
    effect->attachTo(button);
    while (done != 1)
        setPageMode(1);
}

} // namespace gt2k_menu

void playButtonBlinkEffect(GarageButtonAnimation *btn) {
    btn->busy = 1;
    float a = 0.4f;
    for (int i = 0; i < animationFrames; ) {
        ButtonOverlay *overlay = btn->overlay;
        if (overlay != 0) {
            btn->alpha = 1.0f - a;
            overlay->alpha = 1.0f;
        } else {
            btn->alpha = a;
        }
        a += 0.2f;
        if (a > 1.0f) {
            a = 0.4f;
        }
        ++i;
        setPageMode(1);
    }
    btn->alpha = 1.0f;
    if (btn->overlay != 0) {
        btn->overlay->alpha = 1.0f;
    }
    btn->busy = 0;
}

void playButtonFadeEffect(GarageButtonAnimation *btn) {
    btn->busy = 1;
    float a = 1.0f;
    for (int i = 0; i < animationFrames; ) {
        ButtonOverlay *overlay = btn->overlay;
        btn->alpha = a;
        if (overlay != 0) {
            overlay->alpha = a;
        }
        a -= 0.2f;
        if (a < 0.2f) {
            a = 1.0f;
        }
        ++i;
        setPageMode(1);
    }
    btn->alpha = 1.0f;
    if (btn->overlay != 0) {
        btn->overlay->alpha = 1.0f;
    }
    btn->busy = 0;
}

namespace gt2k_menu {
template Cell<Button>::~Cell();
}
