#ifndef GT3_CORE_MENU_CALLBACK_ITEM_H
#define GT3_CORE_MENU_CALLBACK_ITEM_H

#include "core/menu/object.h"
#include "core/menu/page_resources.h"

namespace gt2k_menu {

/* Draws whichever of its items the select callback names. */
class CallbackItem : public Transitive {
    Item **items;
    int count;
    int (*select)(void *);
    void *context;
    int current;
public:
    CallbackItem(int count, int (*select)(void *), void *context);
    virtual ~CallbackItem();
    void addCommand(const void *cmd);
    void setItem(ResourceChild *entry, PageResources *resources, int index);
    void setItem(const char *name, PageResources *resources, int index);
    virtual void onUpdate();
    virtual void onDraw();
};

} // namespace gt2k_menu

#endif
