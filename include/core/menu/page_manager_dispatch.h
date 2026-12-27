#ifndef GT3_CORE_MENU_PAGE_MANAGER_DISPATCH_H
#define GT3_CORE_MENU_PAGE_MANAGER_DISPATCH_H

#include "core/menu/page_resources.h"

namespace gt2k_menu {

struct PageActionEntry {
    const char *name;
    int (*fn)(void *ctx, PageResources *res, ResourceItem *item, void *page, int a0, int a1, PageResources *curRes, void *arg);
};

struct PageNodeInfo {
    unsigned char pad00[0x104];
    int count;
};

struct PageManagerDispatch {
    unsigned char pad00[0x0c];
    PageNodeInfo *node;
    unsigned char pad10[0x1dc - 0x10];
    PageResources *curRes;
    unsigned char pad1E0[0x1e4 - 0x1e0];
    char ring[0xa18 - 0x1e4];
    int arg0;
    int arg1;
    char defaultName[0xae4 - 0xa20];
    int index;
    void *pages[2];
    unsigned char padAF0[0xb0c - 0xaf0];
    PageActionEntry *table;
    int tableCount;
    void *ctx;

    void getCurrentPageName(char *out);
};

} // namespace gt2k_menu

#endif
