#ifndef GT3_CORE_MENU_PAGE_RESOURCES_BUILDER_H
#define GT3_CORE_MENU_PAGE_RESOURCES_BUILDER_H

#include "core/menu/item_def.h"
#include "core/menu/object.h"
#include "core/menu/page_resources.h"

namespace gt2k_menu {

struct PmbNamedNode : ItemDef {};

/* The routines that make a page's items from its resources. */
struct PageResourcesBuilder : PageResources {
    PageResourcesBuilder(void *parent) : PageResources(parent) {}
    Item *createItem(int def, int unused, void *target);
    Item *createFromNode(const PmbNamedNode *node, int unused, void *target);
    int populateGroup(Object *parent);
    ResourceItem *findAnyItem(const char *name) const;
};

/* The routines that slide a page's items in and out. */
struct PageTransitionState : PageResources {
    PageTransitionState(void *parent) : PageResources(parent) {}
    void enterTransition(Transitive *obj);
    void exitTransition(Object *obj);
};

} // namespace gt2k_menu

#endif
