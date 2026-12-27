#ifndef GT3_CORE_MENU_OBJECT_LAYOUTS_H
#define GT3_CORE_MENU_OBJECT_LAYOUTS_H

/* How the menu's objects lie in memory, for the constructors and destructors that are written out
   as functions: they store the tables of the classes and take the members apart themselves. */

struct MenuChild;                   // a menu that one of another menu's items opens

struct CellLayout {                 // a pCell or a pList
    void *links[2];
    const void *dispatch;
};

struct CarCellLayout {              // a car on the garage list: a cell that is also a CarInformation
    CellLayout cell;
    int reserved;
    unsigned char car[476];
    const void *carDispatch;
};

struct ObjectLayout {               // an Object, and so everything on the screen
    ObjectLayout *prev;
    ObjectLayout *next;
    ObjectLayout *first;
    ObjectLayout *last;
    ObjectLayout *parent;
    int state;                      // 0 while alive; the root deletes a dead object some updates later
    float priority;
    const void *dispatch;
};

struct RootLayout : ObjectLayout {
    int paused;                     // while set, nothing under the root is updated
};

struct ItemLayout {
    ObjectLayout object;
    unsigned char item[256 - sizeof(ObjectLayout)];
};

struct ListedItemLayout : ItemLayout {  // an Item that is also a cell of its list
    CellLayout cell;
};

struct LabelledButtonLayout : ListedItemLayout {    // a Button with an Item of its own
    unsigned char button[356 - sizeof(ListedItemLayout)];
    ItemLayout label;
};

struct ButtonRowLayout {            // a ButtonList: an Object that is also the list of its buttons
    ObjectLayout object;
    unsigned char place[176 - sizeof(ObjectLayout)];
    CellLayout buttons;
};

struct LabelledRowLayout : ButtonRowLayout {        // one with an Item of its own
    unsigned char row[296 - sizeof(ButtonRowLayout)];
    ItemLayout label;
};

struct TitleViewLayout {            // an Item that draws a second one after itself
    ItemLayout title;
    ItemLayout second;
};

struct CardMenuLayout {             // a memory card menu: a cell that holds a list
    CellLayout item;
    CellLayout list;
    int initialIndex;
    int allowCancel;
    MenuChild *current;
    int active;
};

struct LayerMenuLayout : CardMenuLayout { // one with a window of its own
    void *resources;
    void *window;
    void *panel;
    int shown;
    int hidesWhenInactive;
};

struct CardMenuItemLayout {         // an item of such a menu: its plain image and its selected one
    CellLayout cell;
    void *images[2];
    int dimmed;
    float phase;
    int animated;
};

struct ActionItemLayout : CardMenuItemLayout { MenuChild *child; };
struct CancelItemLayout : CardMenuItemLayout { int action; };

struct DemoFilesLayout {            // the manager that lists the demonstrations on the disc
    const void *dispatch;
    MenuChild **files;
    int count;
};

struct RenderLayout {               // a render: the root of what it draws follows its table
    const void *dispatch;
    unsigned char root[84];
};

template <int Own> struct ScreenLayout {    // a ControlBase, what the class adds to it, its render
    unsigned char control[652 + Own];
    RenderLayout render;
};

enum { SCREEN_PAGES = 2908 };       // the size of a PageManager

template <int Prize> struct PrizeScreenLayout { // a screen with pages that shows what was won
    unsigned char control[652 + SCREEN_PAGES];
    unsigned char prize[Prize];
    RenderLayout render;
};

struct RegulationResultLayout {     // which rules of a race a car fails
    int failed[7];
    const void *dispatch;
};

inline CellLayout *cellLayout(void *ptr) { return static_cast<CellLayout *>(ptr); }
inline CarCellLayout *carCellLayout(void *ptr) { return static_cast<CarCellLayout *>(ptr); }
inline ObjectLayout *objectLayout(void *ptr) { return static_cast<ObjectLayout *>(ptr); }
inline ListedItemLayout *listedItemLayout(void *ptr) { return static_cast<ListedItemLayout *>(ptr); }
inline TitleViewLayout *titleViewLayout(void *ptr) { return static_cast<TitleViewLayout *>(ptr); }
inline CardMenuLayout *menuLayout(void *ptr) { return static_cast<CardMenuLayout *>(ptr); }
inline LayerMenuLayout *layerMenuLayout(void *ptr) { return static_cast<LayerMenuLayout *>(ptr); }

#endif
