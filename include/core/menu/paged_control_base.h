#ifndef CORE_MENU_PAGED_CONTROL_BASE_H
#define CORE_MENU_PAGED_CONTROL_BASE_H

#include "core/menu/control_base.h"
#include "core/menu/page_manager.h"
#include "core/menu/records_navigation.h"

extern "C" {
void updateControl(void *page);
void resetReplayOwner(void *navigation, int flag);
}

namespace gt2k_menu {
class Object;
}

gt2k_menu::Object *findNamedPageItem(void *resources, const char *name, int flag);

namespace gt2k_menu {

extern int g_loggerRenderFlagA;
extern int g_loggerRenderFlagB;

int loadControlPage(void *page, const void *path);
void unloadControlPage(void *page);

// A menu screen that owns the pages it shows.
class ControlBaseWithPageManager : public ControlBase {
protected:
    PageManager m_pageManager;

    RecordsNavigation *navigation() { return reinterpret_cast<RecordsNavigation *>(&m_pageManager); }

public:
    ControlBaseWithPageManager() : m_pageManager(this) {}
};

} // namespace gt2k_menu

#endif
