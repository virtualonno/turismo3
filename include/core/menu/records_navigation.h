#ifndef GT3_CORE_MENU_RECORDS_NAVIGATION_H
#define GT3_CORE_MENU_RECORDS_NAVIGATION_H

#include "core/menu/page_manager.h"

#ifdef __GNUG__
#pragma interface
#endif

namespace gt2k_menu {

/* A PageManager's fades, pausing and teardown. */
struct PageManagerOps : PageManager {
    PageManagerOps(void *control);

    void pause();
    void resume();
    void clearOverlayAndEffects();
    void spawnFadeOverlay(const void *script);
    void fadeIn();
    void popAllPages();
    void triggerCurrent();
};

/* Moving a PageManager from page to page. */
struct RecordsNavigation : PageManagerOps {
    RecordsNavigation(void *control);

    int open(const char *page, int overrideName);
    void push(int command);
    int enter(int previous);
    int update();
    void restorePage();
    int goBack();
    void close();
    void finish();
};

} // namespace gt2k_menu

#endif
