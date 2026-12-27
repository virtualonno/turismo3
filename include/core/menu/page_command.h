#ifdef __GNUG__
#pragma interface
#endif

#ifndef GT3_CORE_MENU_PAGE_COMMAND_H
#define GT3_CORE_MENU_PAGE_COMMAND_H

namespace gt2k_menu {

// What an entry of a page does: the pages and resources it names, then the event and the action.
struct PageCommand {
    char labels[3][64];
    char eventName[64];
    char actionName[64];
    unsigned short type, flags;
    int arguments[2];
};

} // namespace gt2k_menu

#endif

#if defined(PAGE_MANAGER_OWNER) && !defined(GT3_PAGE_MANAGER_DEFERRED)
#define GT3_PAGE_MANAGER_DEFERRED
__asm__(".comm __tiQ29gt2k_menu11PageManager,8,8");
extern "C" {
extern int __tiQ29gt2k_menu11PageManager[2];
}

struct PageManagerDeferred {
    static void *typeInfo() __asm__("__tfQ29gt2k_menu11PageManager");
};

inline void *PageManagerDeferred::typeInfo() {
    if (!__tiQ29gt2k_menu11PageManager[0]) {
        __rtti_user(__tiQ29gt2k_menu11PageManager, "Q29gt2k_menu11PageManager");
    }
    return __tiQ29gt2k_menu11PageManager;
}

namespace gt2k_menu {

inline void PageManager::setRecords(PageRecord *data, int count, int param) {
    common.setRecords(data, count, param);
    local.setRecords(data, count, param);
}

inline void PageManager::setValues(PageValue *data, int count, int param) {
    common.setValues(data, count, param);
    local.setValues(data, count, param);
}

inline void PageManager::setLinks(PageLink *data, int count, int param) {
    common.setLinks(data, count, param);
    local.setLinks(data, count, param);
}

inline void PageManager::setBindings(PageBinding *data, int count, void *context) {
    bindings.entries = data;
    bindings.count = count;
    bindings.context = context;
}

inline void PageManager::setCallbacks(PageCallback *data, int count, void *context) {
    callbacks.entries = data;
    callbacks.count = count;
    callbacks.context = context;
}

inline void PageManager::setEvents(PageEvent *data, int count, void *context) {
    events.entries = data;
    events.count = count;
    events.context = context;
}

inline void PageManager::setActions(PageAction *data, int count, void *context) {
    actions.entries = data;
    actions.count = count;
    actions.context = context;
}

inline void PageManager::setFactories(PageFactory *data, int count, void *context) {
    factories.entries = data;
    factories.count = count;
    factories.context = context;
}

inline PageDirectory *PageManager::getDirectory() {
    return &directory;
}

inline PageEntry *PageCommandRouter::findPage(const char *name) const {
    return directory.find(name);
}

} // namespace gt2k_menu

inline gt2k_menu::PageResources *pageRouterActive(unsigned int page) {
    return pageRouter(page)->active;
}

namespace gt2k_menu {

inline Object *PageManager::currentRoot() const {
    return roots[depth];
}

} // namespace gt2k_menu

inline gt2k_menu::Object *pageRouterOwner(unsigned int page) {
    return pageRouter(page)->owner;
}

inline void setPageRouterKeepMusic(unsigned int page, unsigned int keep) {
    pageRouter(page)->keepMusic = keep;
}

inline int pageRouterDepth(unsigned int page) {
    return pageRouter(page)->depth;
}

namespace gt2k_menu {

inline Object *PageManager::currentPage() const {
    return pages[depth];
}

} // namespace gt2k_menu

inline gt2k_menu::RouterInput *pageRouterInput(unsigned int page) {
    return pageRouter(page)->input;
}

inline char *pageRouterPageName(unsigned int page) {
    return pageRouter(page)->pageName;
}

inline void setPageRouterLockBack(unsigned int page, unsigned int locked) {
    pageRouter(page)->lockBack = locked;
}

namespace gt2k_menu {

inline void PageManager::suspend() {
    backRequested = 1;
}

} // namespace gt2k_menu

inline int readPageRouterWord(const int *page) {
    return *page;
}

inline int pageRouterResult(unsigned int page) {
    return pageRouter(page)->result;
}

inline void setPageRouterStickLimit(unsigned int page, unsigned int limit) {
    pageRouter(page)->input->stickLimit = limit;
}

inline void clearPageRouterOverlay(unsigned int page) {
    pageRouter(page)->overlay = 0;
}
#endif
