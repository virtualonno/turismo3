#ifndef GT3_CORE_MENU_PAGE_CONTROL_H
#define GT3_CORE_MENU_PAGE_CONTROL_H

#include "core/menu/control_base.h"
#include "core/menu/records_navigation.h"
#include "core/menu/render_base.h"

#ifdef __GNUG__
#pragma interface
#endif

namespace gt2k_menu {

class RecordsMenuArg;

/* A screen of the menu: the controllers it reads, what draws it, and the pages it moves through. */
struct PageControl : ControlBase {
    RenderBase render;
    RecordsNavigation pages;

    PageControl();
};

/* The list of records of one kind, with a button that erases the one selected. */
struct RecordsPage : ControlBase {
    RecordsMenuArg *records;
    int selection;
    RenderBase render;
    RecordsNavigation pages;

    RecordsPage(RecordsMenuArg *arg);
    void open();
    void loadRecords();
    void run();
    void unloadRecords();
    void close();
    void display();
};

/* The menu shown over a paused race. Its pages live in a heap the race lends it. */
struct ShortmenuPage : ControlBase {
    void *heap;
    RenderBase render;
    unsigned char renderState[8];
    RecordsNavigation pages;

    ShortmenuPage();
};

} // namespace gt2k_menu

#endif
