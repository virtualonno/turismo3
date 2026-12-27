#ifndef GT3_CORE_MENU_PAGE_CALLBACK_H
#define GT3_CORE_MENU_PAGE_CALLBACK_H

#include "gt3/edition.h"

// The Japanese release has no dealer list: its table goes straight on to the garage.
#if GT3_REGION_HIDDEN_CARS
#define GT3_DEALER_PAGE_CALLBACK(firstEntry, dealerEntry) firstEntry, dealerEntry
#else
#define GT3_DEALER_PAGE_CALLBACK(firstEntry, dealerEntry) firstEntry
#endif

namespace gt2k_menu {

class Object;
class PageResources;

// A page's button list is built by the callback named after a group in its resources. It receives
// the table's context, the page, that group and the root to attach to.
struct PageCallback {
    typedef void *(*Create)(void *context, void *page, void *group, Object *root,
                            int horizontal, int wrap, PageResources *resources, int start);

    const char *name;
    Create invoke;

    template<class Callback>
    PageCallback(const char *key, Callback callback)
        : name(key), invoke(reinterpret_cast<Create>(callback)) {}
};

} // namespace gt2k_menu

#endif
