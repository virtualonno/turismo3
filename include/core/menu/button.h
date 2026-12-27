#ifndef GT3_CORE_MENU_BUTTON_H
#define GT3_CORE_MENU_BUTTON_H

#include "core/menu/mag_scr.h"
#include "core/menu/object.h"

#ifdef __GNUG__
#pragma interface
#endif

namespace gt2k_menu {

struct ButtonList : Transitive {
    unsigned char listState[40];
    int blinkEnabled;
    unsigned char scrollState[12];
    MenuSpring scrollX, scrollY;
    unsigned char navigation[12];
    Item *focusItem, *disabledItem;
    virtual void onUpdate();
    void deactivate();
    void selectAtOffset(float pos);
    float centerScrollOffset();
    const char *selectedPage();
};

struct ButtonData {
    unsigned char layout[64];
    unsigned flags;
};

struct Button : Item {
    typedef int (*EnableTest)(void *, int);
    void *links[3];
    int horizontal;
    const void *page;
    ButtonList *list;
    int index;
    const ButtonData *data;
    Item *alternate;
    float offset, initialDepth;
    int order, selected, scrolling, state, pending;
    EnableTest test;
    void *context;
    float blink;
    int fixedBlink;
    float localX, localY, screenX, screenY;

    Button(const ButtonData *, const void *);
    void positionInList();
    void setEnableTest(EnableTest, void *);
    int isEnabled() const;
    void beginDraw();
    void drawItem();
    void drawOverlay();
    void endDraw();
    int clipped() const;
    virtual void onUpdate();
    virtual void onDraw();
    float x() const;
    float y() const;
    Item *alternateItem() const;
    void markPending();
    int buttonIndex() const;
    void setOffset(float);
    int getState() const;
    void setState(int);
    int isSelected() const;
};

struct MapButtonList : ButtonList {
    Button *current, *selected, *target;
    int flags;
    float cursorX, cursorY;

    Button *selection() const;
    int atCurrent() const;
    Button *findTarget(float, float);
    void move(float, float);
};

struct Arrow : Item {
    int direction;
    struct ArrowList *list;
    Arrow(int, ArrowList *, const void *, const void *);
    virtual ~Arrow();
    virtual void onUpdate();
};

} // namespace gt2k_menu
#endif
