#ifndef GT3_CORE_MENU_MEMORYCARD_LAYER_H
#define GT3_CORE_MENU_MEMORYCARD_LAYER_H

#include "core/menu/menu_spring.h"
#include "core/menu/plist.h"

namespace gt2k_menu {

struct MemorycardLayer {
    unsigned char transform[32];
    MenuSpring x;
    MenuSpring y;
};

struct MemorycardLayerBounds {
    unsigned char layout[68];
    float x, y, z;
    float width, height;
};

union MenuResponse {
    struct { int action, argument; } fields;
    long value;
    MenuResponse() {}
    MenuResponse(long v) { value = v; }
    MenuResponse(int action, int argument) {
        fields.action = action;
        fields.argument = argument;
    }
};

class MemorycardControl;
class Object;
class PageResources;

class MemorycardMenuItem : public pCell {
    friend class MemorycardMenu;
    friend class MemorycardMenuIterator;
public:
#ifdef GT3_EMIT_MEMORYCARD_MENU_ITEM_RTTI
    virtual ~MemorycardMenuItem() {}
    virtual long update(MemorycardControl *control) = 0;
    virtual int isSelectable(MemorycardControl *control) const = 0;
    virtual void enter(MemorycardControl *, int) {}
    virtual void leave(MemorycardControl *, int) {}
#else
    virtual ~MemorycardMenuItem();
    virtual long update(MemorycardControl *control) = 0;
    virtual int isSelectable(MemorycardControl *control) const = 0;
    virtual void enter(MemorycardControl *control, int selected);
    virtual void leave(MemorycardControl *control, int selected);
#endif
};

class MemorycardMenu : public MemorycardMenuItem, public List<MemorycardMenuItem> {
    int m_initialIndex;
    int m_allowCancel;
    MemorycardMenuItem *m_current;
    int m_active;
public:
    MemorycardMenu(int initialIndex, int allowCancel);
    virtual ~MemorycardMenu();
    virtual long update(MemorycardControl *control);
    // A menu is always selectable as an item of another menu.
    virtual int isSelectable(MemorycardControl *control) const __asm__("memorycardLayerMenuItemDefaultFlag__Fv");
    int isActive() const;
    MemorycardMenuItem *findNext(MemorycardControl *control, MemorycardMenuItem *item);
    MemorycardMenuItem *findPrevious(MemorycardControl *control, MemorycardMenuItem *item);
    void enter(MemorycardControl *control, int selected);
    void leave(MemorycardControl *control, int selected);
    void addItem(MemorycardMenuItem *item) { pushBack(item); }
    void setCurrent(MemorycardMenuItem *item) { m_current = item; }
};

void *initMcMenuA(void *size);
void initMcMenuB(void *ptr);

class MemorycardLayerMenu : public MemorycardMenu {
protected:
    PageResources *m_res;
    Object *m_window;
    MemorycardLayerBounds *m_panel;
    int m_visible;
    int m_cancelable;

public:
    static void *operator new(unsigned int size) { return initMcMenuA(reinterpret_cast<void *>(size)); }
    static void operator delete(void *ptr) { initMcMenuB(ptr); }

    MemorycardLayerMenu(int a1, int a2, PageResources *res, Object *layer, const char *opName, const char *windowName);
    virtual ~MemorycardLayerMenu();
    Object *window() const { return m_window; }
    void setFlag38(int v) { m_cancelable = v; }
};

class MemorycardMenuItemItem : public MemorycardMenuItem {
    unsigned char m_itemState[8];
protected:
    int m_selected;
    float m_phase;
    int m_animated;

public:
    MemorycardMenuItemItem();
    MemorycardMenuItemItem(PageResources *res, Object *window, const char *name);
    virtual ~MemorycardMenuItemItem();
    virtual long update(MemorycardControl *control);
    virtual int isSelectable(MemorycardControl *control) const;
    void setSelected(int selected);
    void setAnimated(int animated);
};

class MemorycardLayerMenuItem : public MemorycardMenuItemItem {
protected:
    MemorycardLayerMenu *m_child;
    int m_enabled;
    int m_port;
    union {
        MemorycardLayer *m_layer;
        int m_available;
    };
    union {
        MemorycardLayerBounds *m_bounds;
        int m_formatted;
    };

public:
    virtual ~MemorycardLayerMenuItem();
    virtual void leave(MemorycardControl *control, int selected);
    virtual long activate(MemorycardControl *control);
    void setPosition(float x, float y);
    float width() const;
    float height() const;
    MemorycardLayer *getLayer() const;
};

} // namespace gt2k_menu

#endif
