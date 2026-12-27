#ifndef GT3_CORE_MENU_NAME_ENTRY_H
#define GT3_CORE_MENU_NAME_ENTRY_H

#include "core/menu/control_base.h"
#include "core/menu/page_manager.h"
#include "core/menu/render_base.h"

// Units that only use the screen leave its table to the one that builds it.
#if defined(__GNUG__) && !defined(NAME_ENTRY_OWNER)
#pragma interface
#endif

namespace gt2k_menu {

/* The screen that asks for the player's name. */
class NameEntryControl : public ControlBase {
public:
    RenderBase render;
    PageManager pages;

    NameEntryControl() : pages(this) {}
    void loadPage();
    void unloadPage();
    void init();
    void stop();
    void run(char *out);
    void execute(char *out);
};

} // namespace gt2k_menu

#endif
