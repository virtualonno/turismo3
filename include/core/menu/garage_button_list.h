#ifndef GT3_CORE_MENU_GARAGE_BUTTON_LIST_H
#define GT3_CORE_MENU_GARAGE_BUTTON_LIST_H

#include "core/menu/car_goods_button_list.h"

struct GarageMenuControl;

namespace gt2k_menu {

class GarageButton : public Button {
public:
    GarageButton(void *garage, ButtonList *owner, int horizontal, PageResources *resources,
                 float offset, const void *layout, const char *name, Item *mark, Item *color,
                 int index, void *sortHolder);
    virtual ~GarageButton();

    void *garage;
    int index;
    Item *markItem;
    Item *colorItem;
    Item primaryLabel, secondaryLabel;
    void *sortHolder;
    char text[64];
    int power;
    int powerRpm;
    virtual void onDraw();
};

class GarageButtonList : public ButtonList {
    void *m_garage;
    const char *m_title;
    GarageMenuControl *m_control;
    Item m_mark;
    Item m_color;
    int *m_order;
    int m_sortMode;
public:
    GarageButtonList(void *garage, const char *title, int horizontal, int wrap, PageResources *resources,
                     const char **names, int count, const ButtonListLayout *layout, int flags,
                     int start, int sortMode, int *order);
    virtual ~GarageButtonList();
    virtual void sort(int (*compare)(const void *, const void *));
    int firstIndex() const;
};

} // namespace gt2k_menu

#endif
