#ifndef GT3_CORE_MENU_RESOURCE_GROUP_H
#define GT3_CORE_MENU_RESOURCE_GROUP_H

namespace gt2k_menu {

struct ResourceChild;
struct ResourceItem;

// A named group in a page's resources: its own children, then the items it refers to.
struct ResourceGroup {
    char name[64];
    int childCount;
    ResourceChild **children;
    int itemCount;
    ResourceItem **items;
};

} // namespace gt2k_menu

#endif
