#include "gt3/compiler.h"
#include "core/menu/operator_base.h"
#include "core/menu/operator_list.h"
#include "core/menu/car_goods_button_list.h"
#include "core/menu/item_state.h"
#include "core/menu/object.h"
#include "core/menu/page_resources.h"
#include "core/menu/rtti_base_desc.h"
#include "core/menu/slider.h"
#include "core/menu/slider_layout.h"
#include "core/menu/smart_index_double_range.h"
#include "core/system/virtual_slot.h"
#include "core/menu/menu_vtable_slots.h"

extern void playMenuSe(int soundId);

extern "C" {
void *sliderButtonTypeFn(void) __asm__("__tfQ29gt2k_menu6Button");
extern int __tiQ29gt2k_menu6Button[4];
extern const RttiBaseDesc sliderBaseDesc[];
}

namespace gt2k_menu {

int g_garageCarDirty = 0;

struct SliderWidgetSpec {
    int minVal;
    int maxVal;
    int defaultVal;
    int step;
    int (*callback)(void *, int, int);
    int mode;
    int activeMin;
    int activeMax;
};

struct SliderPad {
    unsigned char header[0xc8];
    int decide;
    int cancel;
    int left;
    int right;
    int fastLeft;
    int fastRight;
    unsigned char reserved[0xe8 - 0xe0];
    int menu;
};

struct SliderWidgetCell {
    void *prev;
    void *next;
    virtual ~SliderWidgetCell();
};

struct SliderWidgetButton : public Item, public SliderWidgetCell {
    unsigned char buttonState[0x160 - 0x10c];
    virtual ~SliderWidgetButton();
};

class SliderWidget : public SliderWidgetButton {
    void *m_callbackTarget;
    Item m_pinch;
    Item m_pinchPrev;
    Item m_pinchFix;
    SliderWidgetSpec m_spec;
    int m_span;
    int m_showThumb;
    SmartIndexDoubleRange m_index;
    int m_defaultValue;

public:
    virtual void onUpdate();
    virtual ~SliderWidget();
    virtual void onDraw();
    int onPad(const SliderPad *pad);
    int onPadMode0(const SliderPad *pad);
    int onPadMode1(const SliderPad *pad);

private:
    void adjust(int delta) {
        int previous = m_index.rawValue();
        if (m_index.move(delta)) {
            if (m_spec.callback(m_callbackTarget, m_index.rawValue(), 0)) {
                ::playMenuSe(8);
            } else {
                m_index.setValue(previous);
                m_spec.callback(m_callbackTarget, m_index.rawValue(), 0);
                ::playMenuSe(4);
            }
        } else {
            ::playMenuSe(4);
        }
    }
    int hasRange() const { return m_index.getRange() >= 2 ? 1 : 0; }
    void scroll(int delta) {
        if (m_index.move(delta)) {
            ::playMenuSe(8);
            if (hasRange())
                m_spec.callback(m_callbackTarget, m_index.rawValue(), 0);
        } else {
            ::playMenuSe(4);
        }
    }
    // The menu button does nothing in this release; the test for it remains.
    static void onMenu() {}
};

static inline void initThumb(Item &thumb, PageResources *resources, const char *name) {
    const ItemDef *def = reinterpret_cast<const ItemDef *>(resources->hiddenChild(name));
    if (def) {
        const ItemTextureArg *tex = findPageItemResourceTexture__FUiUi(resources, def);
        reinterpret_cast<ItemState *>(&thumb)->setResource(def, tex);
    }
}

Slider::Slider(ButtonList *owner, int horizontal, float offset, PageResources *resources,
               const char *name, const void *layout, int scrollable, int index,
               int param, const SliderSpec &spec)
    : Button(owner, horizontal, offset, resources, name, static_cast<const char *>(layout), scrollable, index),
      m_param(param), m_pinch(0, 0), m_previous(0, 0), m_fixed(0, 0), m_spec(spec), m_showThumb(true) {
    m_defaultValue = m_spec.initial;
    m_span = m_spec.end - m_spec.first;
    m_index.setClamp(ClampIndex);
    m_index.setRange(m_spec.first, m_spec.end);
    m_index.setValue(m_defaultValue);
    m_index.setActiveRange(m_spec.activeFirst, m_spec.activeEnd);
    initThumb(m_pinch, resources, "pinch");
    initThumb(m_previous, resources, "pinch_prev");
    initThumb(m_fixed, resources, "pinch_fix");
    g_garageCarDirty = 0;
}

void SliderLayout::setValue(int value) {
    if (hasRangeInline()) {
        index.setValue(value);
        callback(callbackTarget, *reinterpret_cast<const int *>(&index), 1);
    }
}

void SliderLayout::setRange(int first, int end, int activeFirst, int activeEnd) {
    if (hasRangeInline()) {
        index.setRange(first, end);
        index.setActiveRange(activeFirst, activeEnd);
        span = end - first;
    }
}

int SliderWidget::onPad(const SliderPad *pad) {
    switch (m_spec.mode) {
    case 0:
        return onPadMode0(pad);
    case 1:
        return onPadMode1(pad);
    }
    return 1;
}

int SliderWidget::onPadMode0(const SliderPad *pad) {
    int handled = 0;
    if (pad->decide || pad->cancel) {
        handled = 1;
    } else if (pad->left) {
        adjust(-m_spec.step);
        handled = 0;
    } else if (pad->right) {
        adjust(m_spec.step);
        handled = 0;
    } else if (pad->fastLeft) {
        adjust(-m_spec.step * 10);
        handled = 0;
    } else if (pad->fastRight) {
        adjust(m_spec.step * 10);
        handled = 0;
    }
    return handled;
}

int SliderWidget::onPadMode1(const SliderPad *pad) {
    int handled = 1;
    if (pad->decide) {
        handled = 1;
    } else if (pad->cancel) {
        handled = 1;
    } else if (pad->left) {
        scroll(-m_spec.step);
        handled = 0;
    } else if (pad->right) {
        scroll(m_spec.step);
        handled = 0;
    } else if (pad->menu) {
        onMenu();
    }
    return handled;
}

void SliderLayout::resetValue() {
    index.setValue(defaultValue);
}

void SliderLayout::onUpdate() {
    reinterpret_cast<Button *>(this)->Button::onUpdate();
}

// Centre of the thumb for the value at an offset into the visible span.
float sliderThumbPos(int offset, int itemSize, int span, float centerPos, float trackSize) {
    float pos;
    if (span < 2) {
        pos = centerPos;
    } else {
        float size = itemSize;
        float step = (trackSize - size) / (span - 1);
        pos = centerPos - trackSize * 0.5f + step * offset + size * 0.5f;
    }
    return pos;
}

static inline float springPos(const MenuSpring &s) {
    return s.position;
}

void SliderWidget::onDraw() {
    reinterpret_cast<Button *>(this)->Button::onDraw();
    if (m_spec.mode == 0 && m_defaultValue != m_index.rawValue() && m_showThumb && !g_garageCarDirty) {
        Item *prev = &m_pinchPrev;
        float prevX = sliderThumbPos(m_defaultValue - m_index.getMin(),
                                     static_cast<int>(prev->m_scaleX),
                                     m_span, springPos(m_posX), m_scaleX);
        m_pinchPrev.m_posX.setPosition(prevX);
        m_pinchPrev.m_posY.setPosition(springPos(m_posY));
        prev->Item::onDraw();
    }
    Item *thumb = (m_index.getRange() >= 2) ? &m_pinch : &m_pinchFix;
    float tx = sliderThumbPos(m_index.rawValue() - m_index.getMin(),
                              static_cast<int>(thumb->m_scaleX),
                              m_span, springPos(m_posX), m_scaleX);
    thumb->m_posX.setPosition(tx);
    thumb->m_posY.setPosition(springPos(m_posY));
    thumb->onDraw();
}

int SliderLayout::hasRange() const {
    return index.getRange() >= 2;
}

} // namespace gt2k_menu

ee_u64 pageButtonListField1164Ptr(unsigned int slider) {
    return reinterpret_cast<int>(&reinterpret_cast<gt2k_menu::SliderLayout *>(slider)->index);
}

ee_u64 pageButtonListField1164(unsigned int slider) {
    return *reinterpret_cast<const int *>(&reinterpret_cast<const gt2k_menu::SliderLayout *>(slider)->index);
}

void pageButtonListSetField1160(unsigned int slider, unsigned int visible) {
    reinterpret_cast<gt2k_menu::SliderLayout *>(slider)->showThumb = visible;
    return;
}

namespace gt2k_menu {

void lockSlider() {
    g_garageCarDirty = 1;
}

} // namespace gt2k_menu

__asm__(".comm __tiQ29gt2k_menu6Slider,16,16");

extern "C" {
void slot___tfQ29gt2k_menu6Slider() __asm__("__tfQ29gt2k_menu6Slider");
void slot__$_Q29gt2k_menu6Slider() __asm__("_$_Q29gt2k_menu6Slider");
void slot___lt__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell()
    __asm__("__lt__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell");
void slot___ne__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell()
    __asm__("__ne__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell");
void slot_onUpdate__Q29gt2k_menu12SliderLayout() __asm__("onUpdate__Q29gt2k_menu12SliderLayout");
void slot_onDraw__Q29gt2k_menu12SliderWidget() __asm__("onDraw__Q29gt2k_menu12SliderWidget");
void slot_startItemScript__9gt2k_menuPQ29gt2k_menu4ItemPCv()
    __asm__("startItemScript__9gt2k_menuPQ29gt2k_menu4ItemPCv");
void slot_resetValue__Q29gt2k_menu12SliderLayout() __asm__("resetValue__Q29gt2k_menu12SliderLayout");
void slot_onPad__Q29gt2k_menu12SliderWidgetPCQ29gt2k_menu9SliderPad()
    __asm__("onPad__Q29gt2k_menu12SliderWidgetPCQ29gt2k_menu9SliderPad");
void slot_playButtonDecideEffect__9gt2k_menuPQ29gt2k_menu6Button()
    __asm__("playButtonDecideEffect__9gt2k_menuPQ29gt2k_menu6Button");

extern const VirtualSlot sliderCellVtable[4]
    __asm__("_vt$Q29gt2k_menu6Slider$Q29gt2k_menut4Cell1ZQ29gt2k_menu6Button");
const VirtualSlot sliderCellVtable[4] __attribute__((aligned(8))) = {
    { -256, 0, slot___tfQ29gt2k_menu6Slider },
    { -256, 0, slot__$_Q29gt2k_menu6Slider },
    { 0, 0, slot___lt__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell },
    { 0, 0, slot___ne__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell },
};

extern const VirtualSlot sliderVtable[19] __asm__("_vt$Q29gt2k_menu6Slider");
const VirtualSlot sliderVtable[19] __attribute__((aligned(8))) = {
    { 0, 0, slot___tfQ29gt2k_menu6Slider },
    { 0, 0, slot__$_Q29gt2k_menu6Slider },
    { 0, 0, slot_onUpdate__Q29gt2k_menu12SliderLayout },
    { 0, 0, slot_onDraw__Q29gt2k_menu12SliderWidget },
    { 0, 0, slot_onEvent__Q29gt2k_menu6Object },
    { 0, 0, slot_startItemScript__9gt2k_menuPQ29gt2k_menu4ItemPCv },
    { 0, 0, slot_onScaleHook__Q29gt2k_menu5Image },
    { 0, 0, slot_onStartHook__Q29gt2k_menu10Transitive },
    { 0, 0, slot_onEndHook__Q29gt2k_menu10Transitive },
    { 0, 0, slot_resetValue__Q29gt2k_menu12SliderLayout },
    { 0, 0, slot_setCarGoodsVisible__FUiUi },
    { 0, 0, slot_menuButtonBind },
    { 0, 0, slot_onPad__Q29gt2k_menu12SliderWidgetPCQ29gt2k_menu9SliderPad },
    { 0, 0, slot_menuButtonCancel },
    { 0, 0, slot_menuButtonOnLeave },
    { 0, 0, slot_menuButtonActivate },
    { 0, 0, slot_playButtonDecideEffect__9gt2k_menuPQ29gt2k_menu6Button },
    { 0, 0, slot_garage_button_blink },
    { 0, 0, slot_garage_button_fade },
};

extern int __tiQ29gt2k_menu6Slider[4];

void *sliderTypeFn(void) __asm__("__tfQ29gt2k_menu6Slider");
void *sliderTypeFn(void) {
    if (!__tiQ29gt2k_menu6Slider[0]) {
        sliderButtonTypeFn();
        __rtti_class(__tiQ29gt2k_menu6Slider, "Q29gt2k_menu6Slider", sliderBaseDesc, 1);
    }
    return __tiQ29gt2k_menu6Slider;
}

const RttiBaseDesc sliderBaseDesc[1] = {
    { __tiQ29gt2k_menu6Button, 0x40000000u },
};
}

namespace gt2k_menu {

Slider::~Slider() {}

} // namespace gt2k_menu
