#ifndef GT3_CORE_MENU_COURSE_PAGE_H
#define GT3_CORE_MENU_COURSE_PAGE_H

#include "gt3/edition.h"

#include "core/menu/driver_select_pages.h"
#include "core/menu/page_manager.h"
#include "core/menu/records_menu_arg.h"
#include "core/menu/smart_skip_index.h"

namespace gt2k_menu {

class Item;
class MiniCursor;
class Object;
class PageResources;
class TrialCrossBar;

/* The page manager as the course and class pages reach it. */
struct SelectionPageView {
    char directory[0x1dc];
    PageResources *resources;
    char settings[0xae4 - 0x1e0];
    int active;
    Object *roots[2];
    PageResources *getResources() const { return resources; }
    Object *root() const { return roots[active]; }
};

/* The arcade course page. */
struct CoursePage {
    char input[0x2e4];
    SelectionPageView page;
    char setup[0x38c0 - 0x2e4 - sizeof(SelectionPageView)];
    SmartCourseIndex index;
#if !GT3_DUAL_MPEG_RPC
    char state[0x3a0c - 0x38dc];
#else
    char state[0x3a2c - 0x38dc];
#endif
    int mode;
    char navigation[20];
    Item *arrow, *logo, *doc;
    char panel[88];
    TrialCrossBar *bar;
    MiniCursor *cursor;
    Item *lengthLabel, *map, *length, *area, *surface;

    void createCourse();
    void refreshCourse();
    void createDetails();
};

/* The arcade class page, one class choice for each player. */
struct ClassPage {
    char input[0x2e4];
    SelectionPageView page;
    char setup[0x38dc - 0x2e4 - sizeof(SelectionPageView)];
    SmartIndexT<int> first;
    char choices[0x3974 - 0x38f4];
    SmartIndexT<int> second;
#if !GT3_DUAL_MPEG_RPC
    char state[0x3a18 - 0x398c];
#else
    char state[0x3a38 - 0x398c];
#endif
    Item *disabled;
    Item *left, *right;
    Item *arrow, *logo, *doc;
    char panel[120];
    TrialCrossBar *bar;
    MiniCursor *cursor;

    Item *createDoc(int player);
    void createClass();
    void refreshClass();
};

struct CourseDocOwner {
    unsigned char controlHeader[0x2e4];
    PageManager page;
    unsigned char pageTail[0x38c0 - 0x2e4 - sizeof(PageManager)];
    int selection;
#if !GT3_DUAL_MPEG_RPC
    unsigned char selectionTail[0x3a24 - 0x38c4];
#else
    unsigned char selectionTail[0x3a44 - 0x38c4];
#endif
    Item *arrow;
    unsigned char arrowTail[0x3a4c - 0x3a48];
    Item *docItem;
    unsigned char docTail[0x3aa8 - 0x3a50];
    ScrollTarget *target;

    void createCourseDoc();
};

/* The last arcade choices, kept with the saved game. */
struct ArcadeChoices {
    char options[0x5dc];
    int mode, level, course, carClass, car;
};

static inline ArcadeChoices *lastChoices() {
    return reinterpret_cast<ArcadeChoices *>(reinterpret_cast<char *>(gt2k_game::getGameStatus()) + 0x307c8);
}

struct SelectionInput {
    unsigned char inputState[624];
    bool m_idleExpired;

    const SelectionKeys *keys() const { return reinterpret_cast<const SelectionKeys *>(this); }
    int expired() const { return m_idleExpired; }
    void onUpdate() { reinterpret_cast<ControlBase *>(this)->onUpdate(); }
};

// A page's movie starts one frame after it opens, or six after the choice changes.
enum { OpenMovieDelay = 1, ChangeMovieDelay = 6 };

// Moves one of the page's choices; the left and right keys both step it.
static inline bool stepIndex(int *choice, int delta) {
    return reinterpret_cast<SmartIndexT<int> *>(choice)->move(delta);
}

} // namespace gt2k_menu

#endif
