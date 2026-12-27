#ifndef GT3_CORE_MENU_FREE_BUTTON_H
#define GT3_CORE_MENU_FREE_BUTTON_H

#include "core/menu/car_goods_button_list.h"

namespace gt2k_menu {

/* A button that holds a second list of its own. The lists of neighbouring free buttons act as columns:
   moving across them keeps the selection at the same height. */
class FreeButton : public Button {
    ButtonList *m_list;

public:
    FreeButton(ButtonList *owner, int horizontal, int wrap, float offset, PageResources *resources,
               const ButtonEntry *entry, const void *layout, int names,
               int count, int listHorizontal, int listWrap,
               bool scrollable, int index);
    virtual ~FreeButton();
    virtual void onUpdate();
    virtual void setVisible(int visible);
    virtual void bind(void *owner, void *arg);
    virtual int onPad(void *pad);
    virtual void decide();
    virtual void onSelect();
    virtual void onDeselect();
};

} // namespace gt2k_menu

#endif
