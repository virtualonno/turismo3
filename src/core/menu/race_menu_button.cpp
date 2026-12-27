#include "game/RaceMenuLayer.h"
#include "core/system/video_mode.h"
#include "core/system/virtual_slot.h"
#include "core/menu/operator_base.h"
#include "core/menu/operator_list.h"
#include "core/system/rtti_runtime.h"

extern "C" {
char *strcpy(char *dst, const char *src);
char *strcat(char *dst, const char *src);
void slot___tf24RaceMenuImageBlinkButton() __asm__("__tf24RaceMenuImageBlinkButton");
void slot_tick__29RaceMenuImageBlinkButtonState() __asm__("tick__29RaceMenuImageBlinkButtonState");
void slot_apply__29RaceMenuImageBlinkButtonState() __asm__("apply__29RaceMenuImageBlinkButtonState");
void slot___tf25RaceMenuImageChangeButton() __asm__("__tf25RaceMenuImageChangeButton");
void slot_imageChangeButtonTick() __asm__("imageChangeButtonTick");
void slot_apply__30RaceMenuImageChangeButtonState() __asm__("apply__30RaceMenuImageChangeButtonState");
}

extern const VirtualSlot raceMenuImageBlinkVtable[3] __asm__("_vt$29RaceMenuImageBlinkButtonState");
const VirtualSlot raceMenuImageBlinkVtable[3] __attribute__((aligned(8))) = {
    VIRTUAL_SLOT(__tf24RaceMenuImageBlinkButton),
    VIRTUAL_SLOT(tick__29RaceMenuImageBlinkButtonState),
    VIRTUAL_SLOT(apply__29RaceMenuImageBlinkButtonState),
};

extern const VirtualSlot raceMenuImageChangeVtable[3] __asm__("_vt$30RaceMenuImageChangeButtonState");
const VirtualSlot raceMenuImageChangeVtable[3] __attribute__((aligned(8))) = {
    VIRTUAL_SLOT(__tf25RaceMenuImageChangeButton),
    VIRTUAL_SLOT(imageChangeButtonTick),
    VIRTUAL_SLOT(apply__30RaceMenuImageChangeButtonState),
};

extern gt2k_menu::Item *createRaceItem(RaceMenuPage *page, gt2k_menu::Transitive *parent, const char *name, int front);

struct RaceMenuButtonState {
    bool active;
    int id;
    bool visible;
    bool enabled;
    const VirtualSlot *vtable;

    void apply() {
        const VirtualSlot &slot = vtable[2];
        reinterpret_cast<void (*)(void *)>(slot.function)(
            reinterpret_cast<char *>(this) + slot.adjust);
    }
};

struct RaceMenuImageChangeButtonState : public RaceMenuButtonState {
    gt2k_menu::Item *normalItem;
    gt2k_menu::Item *selectedItem;

    void init(RaceMenuPage *page, gt2k_menu::Transitive *parent, const char *name, int id);
    void apply();
};

struct RaceMenuImageBlinkButtonState : public RaceMenuButtonState {
    gt2k_menu::Item *normalItem;
    gt2k_menu::Item *selectedItem;
    float blink;

    void init(RaceMenuPage *page, gt2k_menu::Transitive *parent, const char *name, int id);
    void tick();
    void apply();
};

void RaceMenuImageChangeButtonState::init(RaceMenuPage *page, gt2k_menu::Transitive *parent, const char *name, int id) {
    char selectedName[128];
    strcpy(selectedName, name);
    strcat(selectedName, "_sel");
    normalItem = createRaceItem(page, parent, name, 1);
    selectedItem = createRaceItem(page, parent, selectedName, 1);
    this->id = id;
    RaceMenuButtonState::apply();
}

static inline void setItemVisible(gt2k_menu::Item *item, bool visible) {
    item->m_visible = visible;
}

void RaceMenuImageChangeButtonState::apply() {
    setItemVisible(normalItem, !active && visible);
    setItemVisible(selectedItem, active && visible);
    if (enabled) {
        normalItem->m_alpha = 1.0f;
    } else {
        normalItem->m_alpha = 0.5f;
    }
}

void RaceMenuImageBlinkButtonState::init(RaceMenuPage *page, gt2k_menu::Transitive *parent, const char *name, int id) {
    char selectedName[128];
    strcpy(selectedName, name);
    strcat(selectedName, "_sel");
    normalItem = createRaceItem(page, parent, name, 1);
    selectedItem = createRaceItem(page, parent, selectedName, 1);
    float *normalOrder = reinterpret_cast<float *>(reinterpret_cast<unsigned char *>(normalItem) + 0x18);
    float *selectedOrder = reinterpret_cast<float *>(reinterpret_cast<unsigned char *>(selectedItem) + 0x18);
    *selectedOrder = *normalOrder + 1.0f;
    this->id = id;
    RaceMenuButtonState::apply();
}

void RaceMenuImageBlinkButtonState::apply() {
    setItemVisible(normalItem, visible);
    blink = 1.0f;
    setItemVisible(selectedItem, visible && active);
    if (enabled) {
        normalItem->m_alpha = 1.0f;
    } else {
        normalItem->m_alpha = 0.5f;
    }
}

void RaceMenuImageBlinkButtonState::tick() {
    if (!active)
        return;
    blink -= 2.0f / VideoFrameRate;
    if (blink < 0.0f)
        blink = 1.0f;
    selectedItem->m_alpha = blink;
}

__asm__(".comm __ti14RaceMenuButton,8,8\n"
        ".comm __ti25RaceMenuImageChangeButton,12,8\n"
        ".comm __ti24RaceMenuImageBlinkButton,12,8");

extern "C" {
extern int __ti14RaceMenuButton[2];
extern int __ti24RaceMenuImageBlinkButton[3];
extern int __ti25RaceMenuImageChangeButton[3];

void *raceMenuButtonTypeFn(void) __asm__("__tf14RaceMenuButton");

void *raceMenuImageBlinkButtonTypeFn(void) __asm__("__tf24RaceMenuImageBlinkButton");
void *raceMenuImageBlinkButtonTypeFn(void) {
    if (!__ti24RaceMenuImageBlinkButton[0]) {
        raceMenuButtonTypeFn();
        __rtti_si(__ti24RaceMenuImageBlinkButton, "24RaceMenuImageBlinkButton", __ti14RaceMenuButton);
    }
    return __ti24RaceMenuImageBlinkButton;
}

void *raceMenuImageChangeButtonTypeFn(void) __asm__("__tf25RaceMenuImageChangeButton");
void *raceMenuImageChangeButtonTypeFn(void) {
    if (!__ti25RaceMenuImageChangeButton[0]) {
        raceMenuButtonTypeFn();
        __rtti_si(__ti25RaceMenuImageChangeButton, "25RaceMenuImageChangeButton", __ti14RaceMenuButton);
    }
    return __ti25RaceMenuImageChangeButton;
}

void imageChangeButtonTick(void) {
}

void *raceMenuButtonTypeFn(void) {
    if (!__ti14RaceMenuButton[0]) {
        __rtti_user(__ti14RaceMenuButton, "14RaceMenuButton");
    }
    return __ti14RaceMenuButton;
}
}
