#ifndef GT3_CORE_MENU_CAR_GOODS_BUTTON_H
#define GT3_CORE_MENU_CAR_GOODS_BUTTON_H

#include "core/menu/car_goods_button_list.h"

namespace gt2k_menu {

struct CarGoodsButton : ButtonList {
    Item soldOut;
    int available;
    CarGoodsButton(int a, int b, int c, float cx, float cy, float w, float h, int names, int count, int flag, int d);
    virtual ~CarGoodsButton();
};

struct WheelShopButton : Button {
    Item *ownedMark;
    Item label;
    char wheelName[64];

    WheelShopButton(ButtonList *list, int horizontal, float offset, PageResources *resources,
                    const char *name, const void *layout, int scrollable, int index, Item *mark);
    virtual ~WheelShopButton();
    virtual void onUpdate();
    virtual void onDraw();
};

struct WheelShopButtonList : ButtonList {
    Item ownedMark;
    int refreshWheel;

    WheelShopButtonList(int a, int b, PageResources *resources, int names, int count,
                        const ButtonListLayout *layout, int flag, int initial);
    virtual ~WheelShopButtonList();
    virtual void onUpdate();
    virtual Button *createListButton(const void *layout, const char *name, float offset, int index);
    virtual void updateEntry(void *input);
};

} // namespace gt2k_menu

#endif
