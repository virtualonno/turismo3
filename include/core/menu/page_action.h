#ifndef GT3_CORE_MENU_PAGE_ACTION_H
#define GT3_CORE_MENU_PAGE_ACTION_H

namespace gt2k_menu {

struct PageCommand;

// Page scripts name an action, which receives the page and the command that names it.
struct PageAction {
    const char *name;
    int (*invoke)(void *page, PageCommand *command);

    template<class Callback>
    PageAction(const char *key, Callback callback)
        : name(key), invoke(reinterpret_cast<int (*)(void *, PageCommand *)>(callback)) {}
};

} // namespace gt2k_menu

#endif
