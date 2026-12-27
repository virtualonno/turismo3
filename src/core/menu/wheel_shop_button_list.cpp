#include "core/camera/menu_car_camera.h"
#include "core/menu/garage_wheel_model.h"
#include "core/menu/item_state.h"
#include "core/menu/result_text.h"
#include "core/menu/rtti_base_desc.h"
#include "core/system/virtual_slot.h"
#include "core/menu/operator_base.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#include "core/menu/operator_list.h"
#include "core/menu/car_goods_button.h"
#include "core/menu/garage_button_list.h"
#include "core/menu/button_list_types.h"
#include "core/menu/smart_index_double_range.h"
#include "core/menu/menu_vtable_slots.h"

struct GarageEntryView;
GarageEntryView *savedGarageSelectedCar(unsigned int status) __asm__("savedGarageSelectedCar__FUi");
const char *carEntrySetting(GarageEntryView *);
int hasGarageWheel(void *status, const char *wheel);
int menuControlSelectUpOrLeft(unsigned int input, unsigned long horizontal);
int menuControlSelectDownOrRight(unsigned int input, unsigned long horizontal);

extern "C" {
void destroyWheelItemBase(void *obj, int flags) __asm__("_$_Q29gt2k_menu4Item");
void destroyWheelButtonBase(void *obj, int flags) __asm__("_$_Q29gt2k_menu6Button");
void destroyWheelButtonListBase(void *obj, int flags) __asm__("_$_Q29gt2k_menu10ButtonList");
void deleteWheelObject(void *ptr) __asm__("__dl__Q29gt2k_menu6ObjectPv");
}

struct WheelShopListObj {
    unsigned char pad00[0x1c];
    void *vtable;
    unsigned char pad20[0xb8 - 0x20];
    void *listVtable;
    unsigned char padBC[0x128 - 0xbc];
    unsigned char item[4];
};

struct WheelShopBtnObj {
    unsigned char pad00[0x1c];
    void *vtable;
    unsigned char pad20[0x108 - 0x20];
    void *cellVtable;
    unsigned char pad10C[0x164 - 0x10c];
    unsigned char item[4];
};

extern const VirtualSlot carGoodsButtonListVtable[3]
    __asm__("_vt$Q29gt2k_menu14CarGoodsButton$Q29gt2k_menut4List1ZQ29gt2k_menu6Button");
extern const VirtualSlot carGoodsButtonVtable[14] __asm__("_vt$Q29gt2k_menu14CarGoodsButton");
extern const VirtualSlot wheelShopButtonCellVtable[4]
    __asm__("_vt$Q29gt2k_menu15WheelShopButton$Q29gt2k_menut4Cell1ZQ29gt2k_menu6Button");
extern const VirtualSlot wheelShopButtonVtable[19] __asm__("_vt$Q29gt2k_menu15WheelShopButton");

namespace gt2k_menu {

struct GoodsIterator {
    pCell *cell;
    const pList *list;
    GoodsIterator(const pList &buttons) : cell(buttons.headLink()), list(&buttons) {}
    Button *next() {
        pCell *cur = cell;
        cell = cur ? cur->nextLink() : 0;
        return static_cast<Button *>(cur);
    }
};

struct GarageWheelStatus {
    unsigned char garage[0x53c];
    GarageWheelModel *model;
};

CarGoodsButton::CarGoodsButton(int a, int b, int c, float cx, float cy, float w, float h,
                               int names, int count, int flag, int d)
    : ButtonList(a, b, c), soldOut("sold_out", reinterpret_cast<void *>(c)) {
    m_posX.setPosition(cx);
    m_posY.setPosition(cy);
    m_scaleX = w;
    m_scaleY = h;
    available = 1;
    initButtonListItems(this, names, count, 0);
    initIndex();
    GarageEntryView *entry = savedGarageSelectedCar(reinterpret_cast<unsigned int>(gt2k_game::getGameStatus()));
    if (entry) {
        const char *current = carEntrySetting(entry);
        GoodsIterator it(*this);
        int index = 0;
        Button *button = 0;
        do {
            if (button) {
                char name[64];
                readMenuArgString(name, static_cast<const char *>(button->m_data));
                if (garageNamesMatch(name, current))
                    break;
                ++index;
            }
            button = it.next();
        } while (button);
        if (button)
            m_index.setValue(index);
    }
    unsigned char *session = reinterpret_cast<unsigned char *>(gt2k_game::getGameStatus()) + 0x307c8;
    *reinterpret_cast<void **>(session + 0x53c) = 0;
}

Button *WheelShopButtonList::createListButton(const void *layout, const char *name, float offset, int index) {
    WheelShopButton *button = new WheelShopButton(this, m_horizontal, offset, m_resources, name, layout,
                                                  m_scrollable, index, &ownedMark);
    button->attachTo(this);
    return button;
}

void WheelShopButtonList::onUpdate() {
    ButtonList::onUpdate();
    ownedMark.onUpdate();
}

void WheelShopButtonList::updateEntry(void *input) {
    if (!size())
        return;
    ButtonList::updateEntry(input);
    unsigned char *status = reinterpret_cast<unsigned char *>(gt2k_game::getGameStatus()) + 0x307c8;
    GarageWheelModel *model = reinterpret_cast<GarageWheelStatus *>(status)->model;
    if (model && (refreshWheel || menuControlSelectUpOrLeft((unsigned int)input, int(m_horizontal)) ||
                  menuControlSelectDownOrRight((unsigned int)input, int(m_horizontal)))) {
        Button *button = static_cast<Button *>(at(m_index.rawValue()));
        WheelShopButton *wheel = dynamic_cast<WheelShopButton *>(button);
        if (wheel) {
            char name[64];
            readMenuArgString(name, static_cast<const char *>(wheel->m_data));
            model->setWheelName(name);
        }
        refreshWheel = 0;
    }
}

WheelShopButton::WheelShopButton(ButtonList *list, int horizontal, float offset, PageResources *resources,
                                 const char *name, const void *layout, int scrollable, int index, Item *mark)
    : Button(list, horizontal, offset, resources, name, static_cast<const char *>(layout), scrollable, index),
      ownedMark(mark), label(0, 0) {
    readMenuArgString(wheelName, name);
    reinterpret_cast<ItemState *>(&label)->setResourceByName(wheelName, resources);
}

void WheelShopButton::onUpdate() {
    Button::onUpdate();
    label.onUpdate();
}

void WheelShopButton::onDraw() {
    beginDraw();
    if (!clipped()) {
        drawItem();
        float x = m_drawX, y = m_drawY;
        label.m_posX.setPosition(x);
        label.m_posY.setPosition(y);
        label.Item::onDraw();
        if (hasGarageWheel(gt2k_game::getGameStatus(), wheelName)) {
            ownedMark->m_posX.setPosition(x);
            ownedMark->m_posY.setPosition(y);
            ownedMark->onDraw();
        }
        drawOverlay();
    }
    endDraw();
}

} // namespace gt2k_menu

__asm__(".comm __tiQ29gt2k_menu19WheelShopButtonList,16,16\n"
        ".comm __tiQ29gt2k_menu15WheelShopButton,16,16");

extern "C" {
void slot___tfQ29gt2k_menu19WheelShopButtonList() __asm__("__tfQ29gt2k_menu19WheelShopButtonList");
void slot__$_Q29gt2k_menu19WheelShopButtonList() __asm__("_$_Q29gt2k_menu19WheelShopButtonList");
void slot_sort__Q29gt2k_menu5pListPFPCvPCv_i() __asm__("sort__Q29gt2k_menu5pListPFPCvPCv_i");
void slot_onUpdate__Q29gt2k_menu19WheelShopButtonList() __asm__("onUpdate__Q29gt2k_menu19WheelShopButtonList");
void slot_createListButton__Q29gt2k_menu19WheelShopButtonListPCvPCcfi()
    __asm__("createListButton__Q29gt2k_menu19WheelShopButtonListPCvPCcfi");
void slot_scrollOffsetForCenter__Q29gt2k_menu10ButtonList()
    __asm__("scrollOffsetForCenter__Q29gt2k_menu10ButtonList");
void slot_updateEntry__Q29gt2k_menu19WheelShopButtonListPv()
    __asm__("updateEntry__Q29gt2k_menu19WheelShopButtonListPv");

void slot___tfQ29gt2k_menu15WheelShopButton() __asm__("__tfQ29gt2k_menu15WheelShopButton");
void slot__$_Q29gt2k_menu15WheelShopButton() __asm__("_$_Q29gt2k_menu15WheelShopButton");
void slot___lt__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell()
    __asm__("__lt__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell");
void slot___ne__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell()
    __asm__("__ne__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell");
void slot_onUpdate__Q29gt2k_menu15WheelShopButton() __asm__("onUpdate__Q29gt2k_menu15WheelShopButton");
void slot_onDraw__Q29gt2k_menu15WheelShopButton() __asm__("onDraw__Q29gt2k_menu15WheelShopButton");
void slot_startItemScript__9gt2k_menuPQ29gt2k_menu4ItemPCv()
    __asm__("startItemScript__9gt2k_menuPQ29gt2k_menu4ItemPCv");
void slot_playButtonDecideEffect__9gt2k_menuPQ29gt2k_menu6Button()
    __asm__("playButtonDecideEffect__9gt2k_menuPQ29gt2k_menu6Button");
}

const VirtualSlot carGoodsButtonListVtable[3] __attribute__((aligned(8))) = {
    { -176, 0, slot___tfQ29gt2k_menu19WheelShopButtonList },
    { -176, 0, slot__$_Q29gt2k_menu19WheelShopButtonList },
    VIRTUAL_SLOT(sort__Q29gt2k_menu5pListPFPCvPCv_i),
};

const VirtualSlot carGoodsButtonVtable[14] __attribute__((aligned(8))) = {
    VIRTUAL_SLOT(__tfQ29gt2k_menu19WheelShopButtonList),
    VIRTUAL_SLOT(_$_Q29gt2k_menu19WheelShopButtonList),
    VIRTUAL_SLOT(onUpdate__Q29gt2k_menu19WheelShopButtonList),
    VIRTUAL_SLOT(onDraw__Q29gt2k_menu8Drawable),
    VIRTUAL_SLOT(onEvent__Q29gt2k_menu6Object),
    VIRTUAL_SLOT(onReserved__Q29gt2k_menu6Objecti),
    VIRTUAL_SLOT(createListButton__Q29gt2k_menu19WheelShopButtonListPCvPCcfi),
    VIRTUAL_SLOT(initButtonListItems__9gt2k_menuPviii),
    VIRTUAL_SLOT(scrollOffsetForCenter__Q29gt2k_menu10ButtonList),
    VIRTUAL_SLOT(currentButton__Q29gt2k_menu10ButtonList),
    VIRTUAL_SLOT(resetScroll__Q29gt2k_menu10ButtonList),
    VIRTUAL_SLOT(buttonListVirtualHead__FUi),
    VIRTUAL_SLOT(updateLevelBase__9gt2k_menuPv),
    VIRTUAL_SLOT(updateEntry__Q29gt2k_menu19WheelShopButtonListPv),
};

const VirtualSlot wheelShopButtonCellVtable[4] __attribute__((aligned(8))) = {
    { -256, 0, slot___tfQ29gt2k_menu15WheelShopButton },
    { -256, 0, slot__$_Q29gt2k_menu15WheelShopButton },
    VIRTUAL_SLOT(__lt__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell),
    VIRTUAL_SLOT(__ne__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell),
};

const VirtualSlot wheelShopButtonVtable[19] __attribute__((aligned(8))) = {
    VIRTUAL_SLOT(__tfQ29gt2k_menu15WheelShopButton),
    VIRTUAL_SLOT(_$_Q29gt2k_menu15WheelShopButton),
    VIRTUAL_SLOT(onUpdate__Q29gt2k_menu15WheelShopButton),
    VIRTUAL_SLOT(onDraw__Q29gt2k_menu15WheelShopButton),
    VIRTUAL_SLOT(onEvent__Q29gt2k_menu6Object),
    VIRTUAL_SLOT(startItemScript__9gt2k_menuPQ29gt2k_menu4ItemPCv),
    VIRTUAL_SLOT(onScaleHook__Q29gt2k_menu5Image),
    VIRTUAL_SLOT(onStartHook__Q29gt2k_menu10Transitive),
    VIRTUAL_SLOT(onEndHook__Q29gt2k_menu10Transitive),
    VIRTUAL_SLOT(carGoodsButtonSlot9Noop),
    VIRTUAL_SLOT(setCarGoodsVisible__FUiUi),
    VIRTUAL_SLOT(menuButtonBind),
    VIRTUAL_SLOT(onCarGoodsPad__Fv),
    VIRTUAL_SLOT(menuButtonCancel),
    VIRTUAL_SLOT(menuButtonOnLeave),
    VIRTUAL_SLOT(menuButtonActivate),
    VIRTUAL_SLOT(playButtonDecideEffect__9gt2k_menuPQ29gt2k_menu6Button),
    VIRTUAL_SLOT(garage_button_blink),
    VIRTUAL_SLOT(garage_button_fade),
};

extern "C" {
void *buttonListTypeFn(void) __asm__("__tfQ29gt2k_menu10ButtonList");
void *buttonTypeFn(void) __asm__("__tfQ29gt2k_menu6Button");
extern int __tiQ29gt2k_menu10ButtonList[4];
extern int __tiQ29gt2k_menu6Button[4];

extern int __tiQ29gt2k_menu19WheelShopButtonList[4];
extern int __tiQ29gt2k_menu15WheelShopButton[4];
extern const RttiBaseDesc wheelShopButtonListBaseDesc[];
extern const RttiBaseDesc wheelShopButtonBaseDesc[];

void *wheelShopButtonListTypeFn(void) __asm__("__tfQ29gt2k_menu19WheelShopButtonList");
void *wheelShopButtonListTypeFn(void) {
    if (!__tiQ29gt2k_menu19WheelShopButtonList[0]) {
        buttonListTypeFn();
        __rtti_class(__tiQ29gt2k_menu19WheelShopButtonList, "Q29gt2k_menu19WheelShopButtonList",
                     wheelShopButtonListBaseDesc, 1);
    }
    return __tiQ29gt2k_menu19WheelShopButtonList;
}

void destroyWheelShopButtonList(WheelShopListObj *list, int flags)
    __asm__("_$_Q29gt2k_menu19WheelShopButtonList");
void destroyWheelShopButtonList(WheelShopListObj *list, int flags) {
    list->listVtable = const_cast<VirtualSlot *>(carGoodsButtonListVtable);
    list->vtable = const_cast<VirtualSlot *>(carGoodsButtonVtable);
    destroyWheelItemBase(list->item, 2);
    destroyWheelButtonListBase(list, 0);
    if (flags & 1) {
        deleteWheelObject(list);
    }
}

void *wheelShopButtonTypeFn(void) __asm__("__tfQ29gt2k_menu15WheelShopButton");
void *wheelShopButtonTypeFn(void) {
    if (!__tiQ29gt2k_menu15WheelShopButton[0]) {
        buttonTypeFn();
        __rtti_class(__tiQ29gt2k_menu15WheelShopButton, "Q29gt2k_menu15WheelShopButton",
                     wheelShopButtonBaseDesc, 1);
    }
    return __tiQ29gt2k_menu15WheelShopButton;
}

const RttiBaseDesc wheelShopButtonListBaseDesc[1] = {
    { __tiQ29gt2k_menu10ButtonList, 0x40000000u },
};

const RttiBaseDesc wheelShopButtonBaseDesc[1] = {
    { __tiQ29gt2k_menu6Button, 0x40000000u },
};

void destroyWheelShopButton(WheelShopBtnObj *btn, int flags)
    __asm__("_$_Q29gt2k_menu15WheelShopButton");
void destroyWheelShopButton(WheelShopBtnObj *btn, int flags) {
    btn->cellVtable = const_cast<VirtualSlot *>(wheelShopButtonCellVtable);
    btn->vtable = const_cast<VirtualSlot *>(wheelShopButtonVtable);
    destroyWheelItemBase(btn->item, 2);
    destroyWheelButtonBase(btn, 0);
    if (flags & 1) {
        deleteWheelObject(btn);
    }
}
}
