#ifndef GT3_CORE_MENU_CONCURRENT_BUTTON_H
#define GT3_CORE_MENU_CONCURRENT_BUTTON_H

#include "core/menu/car_goods_button_list.h"

namespace gt2k_menu {

/* A button that holds a second list, and lets it follow the pad together with the list around it. */
class ConcurrentButton : public Button {
    ButtonList *m_list;

public:
    ConcurrentButton(ButtonList *owner, int horizontal, int wrap, float offset, PageResources *resources,
                     const ButtonEntry *entry, const void *layout, int names,
                     int count, int listHorizontal, int listWrap,
                     bool scrollable, int index);
    virtual ~ConcurrentButton();
    virtual void onUpdate();
    virtual void setVisible(int visible);
    virtual void bind(void *owner, void *arg);
    virtual int onPad(void *pad);
    virtual void decide();
};

} // namespace gt2k_menu

#endif
