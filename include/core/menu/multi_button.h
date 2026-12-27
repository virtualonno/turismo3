#ifndef GT3_CORE_MENU_MULTI_BUTTON_H
#define GT3_CORE_MENU_MULTI_BUTTON_H

#include "core/menu/car_goods_button_list.h"

namespace gt2k_menu {

/* What a page gives a multi button: the function that hears about the choice, and the first choice. */
struct MultiButtonSpec {
    void (*action)(int param, int selection);
    int selection;
    int reserved[2];
};

/* A button that offers several choices in a list of its own and reports the current one. */
class MultiButton : public Button {
    void (*m_action)(int param, int selection);
    int m_selection;
    ButtonList *m_list;
    int m_param;

public:
    MultiButton(ButtonList *owner, int horizontal, int wrap, float offset, PageResources *resources,
                const ButtonEntry *entry, const void *layout, int names,
                int count, int listHorizontal, int listWrap,
                int scrollable, int index, int param, const MultiButtonSpec &spec);
    virtual ~MultiButton();
    virtual void onUpdate();
    virtual void setVisible(int visible);
    virtual void bind(void *owner, void *arg);
    virtual int onPad(void *pad);
    virtual void decide();
};

} // namespace gt2k_menu

#endif
