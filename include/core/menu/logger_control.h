#ifndef GT3_CORE_MENU_LOGGER_CONTROL_H
#define GT3_CORE_MENU_LOGGER_CONTROL_H

#include "core/menu/control_base.h"
#include "core/menu/page_manager.h"
#include "core/menu/render_base.h"

namespace gt2k_menu {

class LoggerRaceReplay;

struct LoggerRender : public RenderBase {
    LoggerRaceReplay *replay; /* the window the race is drawn in, while the page has one */
    LoggerRender();
    virtual ~LoggerRender();
    virtual void draw(RenderContext *context) __asm__("bindLoggerRender__9gt2k_menuPci");
};

} // namespace gt2k_menu

#ifdef GT3_LOGGER_RENDER_DEFERRED
#include "logger_render_deferred.h"
#endif

namespace gt2k_menu {

struct LoggerPage : public PageManager {
    explicit LoggerPage(void *owner);
    virtual ~LoggerPage();
    // The logger's pages have no buttons.
    virtual ButtonList *createPageList(PageEntry *entry, int start) __asm__("getLoggerZero__9gt2k_menuv");
};

/* The screen that plays a saved replay back next to its graphs. */
struct LoggerControl : public ControlBase {
    LoggerRender render;
    LoggerPage page;
    int pageIndex; /* the page to run next: top, replay, graph; 4 leaves */

    LoggerControl();
    virtual ~LoggerControl();
    void runPage(const char *name);
    void runPages();
    void execute();
};

} // namespace gt2k_menu

#endif
