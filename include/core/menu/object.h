#ifndef GT3_CORE_MENU_OBJECT_H
#define GT3_CORE_MENU_OBJECT_H

#if defined(__GNUG__) && defined(GT3_TRANSITIVE_OWNER)
#pragma interface
#endif

#include <stddef.h>
#include "core/menu/menu_spring.h"

#ifdef GT3_TRANSITIVE_OWNER
#include "core/menu/plist.h"
#endif

namespace gt2k_menu {

class Object {
protected:
    Object *m_prevSibling, *m_nextSibling;
    Object *m_firstChild, *m_lastChild;
    Object *m_parent;
    unsigned int m_state;
    float m_priority;

public:
    Object();
    virtual ~Object();
    virtual void onUpdate() __asm__("menuObjectOnUpdate");
    virtual void onDraw() __asm__("menuObjectOnDraw");
    virtual void onEvent();
#ifdef GT3_TRANSITIVE_OWNER
    virtual int onScript(int flags) __asm__("onReserved__Q29gt2k_menu6Objecti");
#else
    virtual void onScript(int flags) __asm__("onReserved__Q29gt2k_menu6Objecti");
#endif

    void attachTo(Object *parent);
    Object *nextSibling() const { return m_nextSibling; }
    Object *firstChild() const { return m_firstChild; }
    Object *parent() const { return m_parent; }
    unsigned int objectState() const { return m_state; }
    float priority() const { return m_priority; }
    void setPriority(float priority) { m_priority = priority; }
    void markDead();
    void broadcastEvent(void *msg);

    static void *operator new(size_t size);
    static void operator delete(void *ptr);
};

class RootObject : public Object {
public:
    bool m_paused;

    RootObject();
    virtual ~RootObject();
    virtual void onUpdate();
    virtual void onDraw();

    void clear();
    void drawTree();
};

class Timer : public Object {
protected:
    void (*m_callback)(void *);
    void *m_arg;
    int m_frames;

public:
    Timer(void (*callback)(void *), void *arg, int frames) {
        m_callback = callback;
        m_arg = arg;
        m_frames = frames;
    }
    virtual ~Timer();
};

#ifdef GT3_TRANSITIVE_OWNER
struct DrawableColor {
    float r, g, b, a;
    DrawableColor() {
        r = 0.502f;
        g = 0.502f;
        b = 0.502f;
        a = 0.502f;
    }
};

class Drawable : public Object {
public:
    MenuSpring m_posX;
    MenuSpring m_posY;
    float m_scaleX;
    float m_scaleY;
    DrawableColor m_colors[4];
    int m_uv[2];
    int m_setupDraw;
    int m_charLimit;
    int m_rect[3];
    int m_anchor;
    int m_anchorAxes;
    float m_alpha;
    int m_transitiveFlag;
    int m_visible;

    Drawable() : m_scaleX(100.0f), m_scaleY(100.0f) {
        m_uv[0] = 0;
        m_uv[1] = 0;
        m_setupDraw = 0;
        m_charLimit = 0;
        m_rect[0] = 0;
        m_rect[1] = 0;
        m_rect[2] = 0;
        m_anchor = 0;
        m_alpha = 1.0f;
        m_transitiveFlag = 0;
        m_visible = 1;
    }
    virtual void onDraw();
};

class Transitive : public Drawable {
public:
    TransitiveOpList m_ops;
    int m_ordered;
    int m_active;

    Transitive();
    virtual ~Transitive();
    virtual void onUpdate();
    virtual int onScript(int flags) __asm__("onReserved__Q29gt2k_menu10Transitivei");
    virtual void onScaleHook() __asm__("onTransitiveSlot6__Q29gt2k_menu10Transitive");
    virtual void onStartHook();
    virtual void onEndHook();

    float getRenderX() const;
    float getRenderY() const;
    float getGlobalX() const;
    float getGlobalY() const;
};
#else
class Drawable : public Object {
public:
    virtual ~Drawable();
    virtual void onDraw();
};

class Transitive : public Drawable {
public:
    MenuSpring m_posX;
    MenuSpring m_posY;
    float m_scaleX;
    float m_scaleY;
    float m_colors[4][4];
    float m_uv[2];
    void (*m_setupDraw)();
    float m_charLimit;
    float m_rect[3];
    Transitive *m_anchor;
    int m_anchorAxes; /* 1 follows the anchor in x, 2 in y */
    float m_alpha;
    int m_transitiveFlag;
    bool m_visible;
    unsigned char m_transitiveTail[12];
    int m_ordered;
    int m_active;

    Transitive();
    virtual ~Transitive();
    virtual void onUpdate();
    virtual void onScript(int flags) __asm__("onReserved__Q29gt2k_menu10Transitivei");
    virtual void onScaleHook() __asm__("onTransitiveSlot6__Q29gt2k_menu10Transitive");
    virtual void onStartHook();
    virtual void onEndHook();

    float getRenderX() const;
    float getRenderY() const;
    float getGlobalX() const;
    float getGlobalY() const;
};
#endif

class Rectangle : public Transitive {
protected:
    int m_borderMode;
    float m_borderWidth;

public:
    Rectangle() : m_borderMode(0), m_borderWidth(0) {}
    virtual void onDraw();
};

class Image : public Rectangle {
protected:
    void *m_texture;
    int m_uvMode, m_textureIndex;

public:
    Image() : m_texture(0), m_uvMode(0), m_textureIndex(0) {}
    virtual void onScaleHook();
};

struct ItemDef;
class Item : public Image {
protected:
    float m_textPosition, m_textSpeed, m_textWidth;
    const ItemDef *m_def;
    void *m_allocatedTexture;
    char *m_text;

public:
    unsigned int m_color;

protected:
    float m_offsetX, m_offsetY;
    int m_disabled;
    void showItem();

public:
    Item(int data = 0, int arg = 0);
    Item(const void *data, const void *arg);
    Item(const char *name, const void *arg);
    // The rectangle overload uses the Item vtable; its callers use the SteeringItem name.
    Item(const char *name, void *resources, void *rect) __asm__("__Q29gt2k_menu12SteeringItemPCcPvT2");
    virtual ~Item();
    void setText(const char *text);
    void setDisabled(int disabled) { m_disabled = disabled; }
    virtual void onUpdate();
    virtual void onDraw();
#ifdef GT3_TRANSITIVE_OWNER
    virtual int onScript(int flags)
#else
    virtual void onScript(int flags)
#endif
        __asm__("startItemScript__9gt2k_menuPQ29gt2k_menu4ItemPCv");
    friend int startItemScript(Item *item, const void *script);
};

} // namespace gt2k_menu

#endif
