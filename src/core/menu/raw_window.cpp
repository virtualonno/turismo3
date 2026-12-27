#include "core/menu/operator_base.h"
#include "core/menu/smart_index_double_range.h"
#include "core/menu/operator_list.h"
#include "gt3/compiler.h"
#include "core/graphics/pgl.h"
#include "core/menu/focus_window.h"
#include "core/menu/garage_panel_entries.h"
#include "core/menu/interrupt_lock.h"
#include "core/menu/item_state.h"
#include "core/menu/menu_color.h"
#include "core/menu/menu_spring.h"
#include "core/menu/object.h"
#include "core/menu/page_directory.h"
#include "core/menu/page_resources.h"
#include "core/menu/page_resources_builder.h"
#include "core/menu/raw_animation.h"
#include "core/menu/raw_factory.h"
#include "core/menu/transitive_offsets.h"
#include "core/system/audio_rpc.h"
#include "core/system/virtual_slot.h"
#include <string.h>

void *findPageItemResourceTexture(unsigned int resources, unsigned int item);

namespace gt2k_menu {

extern void clipRect(float x, float y, float w, float h);

enum ClipEdge { ClipLeft, ClipTop, ClipRight, ClipBottom };
static float fullWindowClip[4] = { 0.0f, 0.0f, 640.0f, 448.0f };
float g_rawWindowClip[4] = { 0.0f, 0.0f, 640.0f, 448.0f };

void applyRawWindowClip() {
    float x = g_rawWindowClip[ClipLeft];
    float y = g_rawWindowClip[ClipTop];
    float w = g_rawWindowClip[ClipRight] - x;
    float h = g_rawWindowClip[ClipBottom] - y;
    clipRect(x, y, w, h);
}

struct RawWindowOwner {
    unsigned char pad[0x284];
    void *pageDirectory;
};

RawWindow::RawWindow(const RawWindowParam *param)
    : Item(param->words[3], reinterpret_cast<int>(findPageItemResourceTexture(param->words[1], param->words[3]))),
      m_resources(param->resources()),
      m_pageDirectory(param->owner()->pageDirectory),
      m_windowDef(param->def()),
      m_layoutDef(param->def()),
      m_windowName(reinterpret_cast<const char *>(m_windowDef)),
      m_ignoreParentClip(0),
      m_shown(1),
      m_clipChildren(0) {
    float (*base)[4] = m_baseColors;
    int i = 3;
    const float (*color)[4] = m_colors;
    do {
        (*base)[0] = (*color)[0];
        (*base)[1] = (*color)[1];
        (*base)[2] = (*color)[2];
        (*base)[3] = (*color)[3];
        ++color;
        ++base;
    } while (--i != -1);
    m_focusImage = 0;
    m_focus = 0;
    m_brightness = 2.0f;
    m_windowAlpha = 0.0f;
    m_windowFlag = 1;
    m_windowState = 0;
    m_windowReserved = 0;
    m_animation = new RawAnimScroll;
    m_shiftX = 0.0f;
    m_shiftY = 0.0f;
    m_shiftReserved = 0;
    m_animation->setTarget(this);
}

RawWindow::~RawWindow() {
    delete m_animation;
}

struct RawAnimWave4View {
    unsigned char pad00[0x1c];
    const VirtualSlot *vtbl;
};

struct RawAnimWave4;

struct RawWindowTreeView {
    Object *field00;
    Object *next;
    Object *child;
    Object *field0c;
    Object *parent;
    unsigned char pad14[0x1c - 0x14];
    const VirtualSlot *vtbl;
    unsigned char pad20[364 - 0x20];
    int focusedChild;
    int propagateFocus;
    unsigned char pad174[0x180 - 372];
    RawAnimWave4 *animation;
    unsigned char pad184[396 - 0x184];
    RawWindow *lastNotifySender;
};

class RawWindowWave4 : public RawWindow {
public:
    explicit RawWindowWave4(const RawWindowParam *param);
    virtual ~RawWindowWave4();
    void onUpdate();
    int layoutTree();
    void renderTree();
    void setFocusTree(int focus);
    int dispatchNotify(int msg, int arg);
    int relayNotify(RawWindow *sender, RawWindow *orig, int msg, int arg);
    void setAnimation(RawAnimWave4 *anim);
};

static inline Object *objNext(void *o) {
    return reinterpret_cast<RawWindowTreeView *>(o)->next;
}
static inline Object *objChild(void *o) {
    return reinterpret_cast<RawWindowTreeView *>(o)->child;
}
static inline Object *objParent(Object *o) {
    return reinterpret_cast<RawWindowTreeView *>(o)->parent;
}
static inline RawWindowTreeView *treeView(RawWindow *w) {
    return reinterpret_cast<RawWindowTreeView *>(w);
}
static inline RawWindow *adjustedWindow(RawWindow *w, short adj) {
    return reinterpret_cast<RawWindow *>(reinterpret_cast<unsigned char *>(w) + adj);
}
static inline RawAnimWave4 *adjustedAnim(RawAnimWave4 *a, short adj) {
    return reinterpret_cast<RawAnimWave4 *>(reinterpret_cast<unsigned char *>(a) + adj);
}
static inline RawWindow *toRawWindow(Object *o) {
    return o ? dynamic_cast<RawWindow *>(o) : 0;
}

void RawWindowWave4::onUpdate() {
    Item::onUpdate();
    RawAnimation *anim = reinterpret_cast<RawAnimation *>(treeView(this)->animation);
    anim->update();
    RawWindow *parent = objParent(this) ? dynamic_cast<RawWindow *>(objParent(this)) : 0;
    if (!parent) {
        layoutTree();
        renderTree();
    }
    onRawSlot10();
}

int RawWindowWave4::layoutTree() {
    RawWindowWave4 *child = static_cast<RawWindowWave4 *>(dynamic_cast<RawWindow *>(objChild(this)));
    while (child) {
        if (!child->layoutTree())
            return 0;
        child = static_cast<RawWindowWave4 *>(dynamic_cast<RawWindow *>(objNext(child)));
    }
    typedef int (*Slot16Fn)(RawWindow *);
    const VirtualSlot &slot = treeView(this)->vtbl[16];
    return reinterpret_cast<Slot16Fn>(slot.function)(adjustedWindow(this, slot.adjust));
}

void RawWindowWave4::renderTree() {
    onRawSlot11();
    RawWindowWave4 *child = static_cast<RawWindowWave4 *>(dynamic_cast<RawWindow *>(objChild(this)));
    while (child) {
        child->renderTree();
        child = static_cast<RawWindowWave4 *>(dynamic_cast<RawWindow *>(objNext(child)));
    }
    onRawSlot12();
}

} // namespace gt2k_menu

extern "C" void rawWindowSlot11Noop(void) {
}

extern "C" void rawWindowSlot12Noop(void) {
}

extern "C" void rawWindowSlot10Noop(void) {
}

namespace gt2k_menu {

class RawWindowClip {
    unsigned char pad00[0x38];
    float m_scaleX;
    float m_scaleY;
    unsigned char pad40[0x1a0 - 0x40];
    int m_clipVisible;

public:
    void intersectClip();
    void drawClipped();
};

static inline void resetWindowClip() {
    float *out = &g_rawWindowClip[ClipLeft];
    int i = 3;
    const float *in = fullWindowClip;
    do {
        *out++ = *in++;
    } while (--i != -1);
}

void RawWindowClip::drawClipped() {
    resetWindowClip();
    intersectClip();
    m_clipVisible = 1;
    if (g_rawWindowClip[ClipLeft] >= g_rawWindowClip[ClipRight] ||
        g_rawWindowClip[ClipTop] >= g_rawWindowClip[ClipBottom])
        m_clipVisible = 0;
    if (m_clipVisible) {
        applyRawWindowClip();
        reinterpret_cast<RawWindow *>(this)->onRawSlot13();
        reinterpret_cast<RawWindow *>(this)->onRawSlot14();
        resetWindowClip();
        applyRawWindowClip();
    }
}

void rawWindowDrawThunk(Item *item) {
    item->Item::onDraw();
}

void RawWindow::drawDebugBounds() {
    float alpha = m_windowAlpha;
    if (alpha != 0.0f) {
        pglColor4f(1.0f, 1.0f, 1.0f, alpha);
        float x = getGlobalLeft();
        float y = getGlobalTop();
        pglFillRect(static_cast<int>(x), static_cast<int>(y),
                    static_cast<int>(x + m_scaleX), static_cast<int>(y + m_scaleY));
    }
}

void RawWindowClip::intersectClip() {
    if (*reinterpret_cast<const int *>(reinterpret_cast<const unsigned char *>(this) + 0x11c)) {
        float ax, ay;
        reinterpret_cast<const TransitiveWave4 *>(this)->getAccumPos(&ax, &ay);
        float w = m_scaleX;
        float h = m_scaleY;
        float x0 = ax - w * 0.5f;
        float y0 = ay - h * 0.5f;
        float x1 = x0 + w;
        float y1 = y0 + h;
        if (x0 > g_rawWindowClip[ClipLeft]) {
            g_rawWindowClip[ClipLeft] = x0;
        }
        if (y0 > g_rawWindowClip[ClipTop]) {
            g_rawWindowClip[ClipTop] = y0;
        }
        if (x1 < g_rawWindowClip[ClipRight]) {
            g_rawWindowClip[ClipRight] = x1;
        }
        if (y1 < g_rawWindowClip[ClipBottom]) {
            g_rawWindowClip[ClipBottom] = y1;
        }
        if (g_rawWindowClip[ClipLeft] >= g_rawWindowClip[ClipRight]) {
            g_rawWindowClip[ClipLeft] = g_rawWindowClip[ClipRight];
        }
        if (g_rawWindowClip[ClipTop] >= g_rawWindowClip[ClipBottom]) {
            g_rawWindowClip[ClipTop] = g_rawWindowClip[ClipBottom];
        }
    }
    if (!*reinterpret_cast<const int *>(reinterpret_cast<const unsigned char *>(this) + 0x114)) {
        Object *parentObj = objParent(reinterpret_cast<Object *>(this));
        RawWindowClip *parent = parentObj
            ? reinterpret_cast<RawWindowClip *>(dynamic_cast<RawWindow *>(parentObj))
            : 0;
        if (parent) {
            parent->intersectClip();
        }
    }
}

int RawWindow::dispatchKeyEvent() {
    if (m_windowState) {
        return onKeyEvent(reinterpret_cast<RawEvent *>(m_windowState));
    }
    return 1;
}

int RawWindow::onKeyEvent(RawEvent *event) {
    if (!isHierarchyVisible()) {
        return 1;
    }
    int prev = *reinterpret_cast<int *>(reinterpret_cast<unsigned char *>(this) + 376);
    *reinterpret_cast<int *>(reinterpret_cast<unsigned char *>(this) + 380) = prev;
    const unsigned char *e = reinterpret_cast<const unsigned char *>(event);
    if (*reinterpret_cast<const int *>(e + 232)) {
        return postNotify(1, 0);
    }
    if (*reinterpret_cast<const int *>(e + 236)) {
        return postNotify(2, 0);
    }
    if (*reinterpret_cast<const int *>(e + 200)) {
        return postNotify(3, 0);
    }
    if (*reinterpret_cast<const int *>(e + 204)) {
        return postNotify(4, 0);
    }
    if (*reinterpret_cast<const int *>(e + 208)) {
        return postNotify(5, 0);
    }
    if (*reinterpret_cast<const int *>(e + 212)) {
        return postNotify(6, 0);
    }
    return prev ^ 1;
}

struct RawWindowActiveView {
    Object *field00;
    Object *next;
    Object *child;
    unsigned char pad0c[0x1c - 0x0c];
    const VirtualSlot *vtbl;
    unsigned char pad20[0x170 - 0x20];
    int propagateActive;
    int activeFlag;
};

class RawWindowActive {
    unsigned char m_base[sizeof(RawWindow)];

public:
    void setActiveFlag(int active);
};

void RawWindowActive::setActiveFlag(int active) {
    RawWindowActiveView *self = reinterpret_cast<RawWindowActiveView *>(this);
    self->activeFlag = active;
    if (self->propagateActive) {
        RawWindow *child = toRawWindow(objChild(this));
        while (child) {
            typedef void (*SlotFn)(RawWindow *, int);
            const VirtualSlot &slot = reinterpret_cast<RawWindowActiveView *>(child)->vtbl[15];
            reinterpret_cast<SlotFn>(slot.function)(
                reinterpret_cast<RawWindow *>(reinterpret_cast<unsigned char *>(child) + slot.adjust),
                self->activeFlag);
            child = toRawWindow(objNext(child));
        }
    }
    typedef void (*SlotFn)(RawWindow *, int);
    const VirtualSlot &slot = self->vtbl[21];
    reinterpret_cast<SlotFn>(slot.function)(
        reinterpret_cast<RawWindow *>(reinterpret_cast<unsigned char *>(this) + slot.adjust),
        self->activeFlag != 0);
}

void RawWindowWave4::setFocusTree(int focus) {
    if (focus != m_focus) {
        typedef void (*StateChangeFn)(RawWindow *);
        const VirtualSlot &slot = treeView(this)->vtbl[22];
        short adj = slot.adjust;
        StateChangeFn fn = reinterpret_cast<StateChangeFn>(slot.function);
        m_focus = focus;
        fn(adjustedWindow(this, adj));
    }
    if (!focus) {
        treeView(this)->focusedChild = 0;
    }
    if (treeView(this)->propagateFocus) {
        RawWindowWave4 *child = static_cast<RawWindowWave4 *>(dynamic_cast<RawWindow *>(objChild(this)));
        while (child) {
            typedef void (*SetFocusFn)(RawWindow *, int);
            const VirtualSlot &slot = treeView(child)->vtbl[21];
            short adj = slot.adjust;
            SetFocusFn fn = reinterpret_cast<SetFocusFn>(slot.function);
            fn(adjustedWindow(child, adj), focus);
            child = static_cast<RawWindowWave4 *>(dynamic_cast<RawWindow *>(objNext(child)));
        }
    }
}

struct RawItemView : ItemState {
    const PageResources *resources;
    void *pageDirectory;
    const ItemDef *windowDef;
    const ItemDef *layoutDef;
};

void refreshRawItemResource(RawItemView *item, int keepSize, int keepPos);

inline void FocusWindow::restoreColors() {
    MenuColor *dest = reinterpret_cast<MenuColor *>(m_colors);
    int i = 3;
    const MenuColor *src = reinterpret_cast<const MenuColor *>(m_baseColors);
    do {
        dest->copyFrom(src);
        ++src;
        ++dest;
    } while (--i != -1);
    m_color = 0;
    refreshRawItemResource(reinterpret_cast<RawItemView *>(this), 0, 0);
}

void RawWindow::setFocus(int focus) {
    const char *image = m_focusImage;
    if (focus && image) {
        setImage(image, 0, 0);
    } else {
        FocusWindow *window = static_cast<FocusWindow *>(this);
        window->restoreColors();
        if (focus)
            window->tint(window->brightness());
    }
}

void FocusWindow::tint(float brightness) {
    restoreColors();
    int enabled = disableInterrupts();
    for (int i = 0; i < 4; ++i) {
        float *color = m_colors[i];
        color[0] *= brightness;
        color[1] *= brightness;
        color[2] *= brightness;
    }
    if (enabled)
        EI();
    const ItemDef *def = m_def;
    if ((def->flags & 4) && def->textDef) {
        MenuColor color(def->textDef->color);
        color.r *= brightness;
        color.g *= brightness;
        color.b *= brightness;
        m_color = color.pack(1.0f);
    }
}

void RawWindow::setFocusImage(const char *name) {
    if (name)
        m_focusImage = name;
}

int RawWindow::onNotify(RawWindow *, int, int) {
    return 1;
}

int RawWindowWave4::relayNotify(RawWindow *sender, RawWindow *orig, int msg, int arg) {
    treeView(this)->lastNotifySender = sender;
    RawWindow *parent = objParent(this) ? dynamic_cast<RawWindow *>(objParent(this)) : 0;
    int ret = onNotify(orig, msg, arg);
    if (!ret) {
        return 0;
    }
    if (!parent) {
        return 1;
    }
    typedef int (*PostNotifyFn)(RawWindow *, RawWindow *, RawWindow *, int, int);
    const VirtualSlot &slot = treeView(parent)->vtbl[19];
    return reinterpret_cast<PostNotifyFn>(slot.function)(adjustedWindow(parent, slot.adjust), parent, orig, msg, arg);
}

int RawWindowWave4::dispatchNotify(int msg, int arg) {
    treeView(this)->lastNotifySender = 0;
    RawWindow *parent = objParent(this) ? dynamic_cast<RawWindow *>(objParent(this)) : 0;
    int ret = onNotify(this, msg, arg);
    if (!ret) {
        return 0;
    }
    if (!parent) {
        return 1;
    }
    typedef int (*PostNotifyFn)(RawWindow *, RawWindow *, RawWindow *, int, int);
    const VirtualSlot &slot = treeView(parent)->vtbl[19];
    return reinterpret_cast<PostNotifyFn>(slot.function)(adjustedWindow(parent, slot.adjust), this, this, msg, arg);
}

} // namespace gt2k_menu

extern "C" float getHalfWidth__CQ29gt2k_menu9RawWindow(unsigned int param_0) {
    return *(float *)(unsigned char *)(param_0 + 56) * 0.5f;
}

extern "C" float getHalfHeight__CQ29gt2k_menu9RawWindow(unsigned int param_0) {
    return *(float *)(unsigned char *)(param_0 + 60) * 0.5f;
}

namespace gt2k_menu {

float RawWindow::getLocalLeft() const {
    const RawWindow *anchor = static_cast<const RawWindow *>(m_anchor);
    float half = anchor ? anchor->m_scaleX * 0.5f : 0.0f;
    float pos = m_posX.position;
    return (pos - getHalfWidth()) + half;
}

float RawWindow::getLocalTop() const {
    const RawWindow *anchor = static_cast<const RawWindow *>(m_anchor);
    float half = anchor ? anchor->m_scaleY * 0.5f : 0.0f;
    float pos = m_posY.position;
    return (pos - getHalfHeight()) + half;
}

float RawWindow::getGlobalLeft() const {
    return getGlobalX() - getHalfWidth();
}

float RawWindow::getGlobalTop() const {
    return getGlobalY() - getHalfHeight();
}

void RawWindow::setLocalLeft(float x) {
    const RawWindow *anchor = static_cast<const RawWindow *>(m_anchor);
    float half = anchor ? anchor->m_scaleX * 0.5f : 0.0f;
    m_posX.setPosition(x - half + getHalfWidth());
}

void RawWindow::setLocalTop(float y) {
    const RawWindow *anchor = static_cast<const RawWindow *>(m_anchor);
    float half = anchor ? anchor->m_scaleY * 0.5f : 0.0f;
    m_posY.setPosition(y - half + getHalfHeight());
}

void RawWindow::setWidthKeepLeft(float w) {
    MenuSpring *spring = &m_posX;
    float prevX = spring->position;
    float left = getLocalLeft();
    m_scaleX = w;
    setLocalLeft(left);
    m_shiftX = prevX - spring->position;
    propagateShiftFromRoot();
    m_shiftX = 0.0f;
}

void RawWindow::setHeightKeepTop(float h) {
    MenuSpring *spring = &m_posY;
    float prevY = spring->position;
    float top = getLocalTop();
    m_scaleY = h;
    setLocalTop(top);
    m_shiftY = prevY - spring->position;
    propagateShiftFromRoot();
    m_shiftY = 0.0f;
}

void RawWindow::setAnchor(RawWindow *anchor) {
    float x = getGlobalLeft();
    float y = getGlobalTop();
    m_anchorAxes = 3;
    m_anchor = anchor;
    if (anchor) {
        x -= anchor->getGlobalLeft();
        y -= anchor->getGlobalTop();
    }
    setLocalLeft(x);
    setLocalTop(y);
}

void RawWindowWave4::setAnimation(RawAnimWave4 *anim) {
    RawAnimWave4 *old = treeView(this)->animation;
    if (old) {
        typedef void (*SetOwnerFn)(RawAnimWave4 *, RawWindow *);
        const VirtualSlot &slot = reinterpret_cast<RawAnimWave4View *>(old)->vtbl[6];
        reinterpret_cast<SetOwnerFn>(slot.function)(adjustedAnim(old, slot.adjust), 0);
        RawAnimWave4 *old2 = treeView(this)->animation;
        if (old2) {
            typedef void (*DtorFn)(RawAnimWave4 *, int);
            const VirtualSlot &dtorSlot = reinterpret_cast<RawAnimWave4View *>(old2)->vtbl[1];
            reinterpret_cast<DtorFn>(dtorSlot.function)(adjustedAnim(old2, dtorSlot.adjust), 3);
        }
    }
    if (anim) {
        typedef void (*SetOwnerFn)(RawAnimWave4 *, RawWindow *);
        const VirtualSlot &slot = reinterpret_cast<RawAnimWave4View *>(anim)->vtbl[6];
        reinterpret_cast<SetOwnerFn>(slot.function)(adjustedAnim(anim, slot.adjust), this);
    }
    treeView(this)->animation = anim;
}

void RawWindow::propagateShiftFromRoot() {
    RawWindow *cur = this;
    RawWindow *root = 0;
    while (cur) {
        root = cur;
        cur = toRawWindow(cur->m_parent);
    }
    while (root) {
        root->propagateShift();
        root = toRawWindow(root->m_nextSibling);
    }
}

void RawWindow::propagateShift() {
    for (RawWindow *w = toRawWindow(m_firstChild);
         w;
         w = toRawWindow(w->m_nextSibling)) {
        w->propagateShift();
    }
    RawWindow *parent = toRawWindow(m_parent);
    if (parent) {
        MenuSpring *sx = &m_posX;
        sx->setPosition(sx->position + parent->m_shiftX);
        MenuSpring *sy = &m_posY;
        sy->setPosition(sy->position + parent->m_shiftY);
    }
}

struct RawWindowParamFull {
    int field0;
    const PageResources *res;
    int field8;
    const ResourceChild *child;
    int a;
    int b;
    int c;
    int d;
};

// Returns 0 when the name has no suffix, though the copy is made either way.
char *stripUnderscoreSuffix(char *dst, const char *src) {
    strcpy(dst, src);
    char *p = strchr(dst, '_');
    if (p) {
        *p = '\0';
        p = dst;
    }
    return p;
}

RawWindow *createRawWindowWithChild(const char *className, const char *childName, const RawWindowParam *base, int a, int b, int c, int d);

RawWindow *createChildWindow(RawWindow *parent, const char *className, const char *childName, const RawWindowParam *base, int a, int b, int c, int d) {
    RawWindow *win = createRawWindowWithChild(className, childName, base, a, b, c, d);
    if (win) {
        win->attachTo(parent);
        win->setAnchor(parent);
    }
    return win;
}

static inline void initWindowParam(RawWindowParam &param, const RawWindowParam *base, const ItemDef *item) {
    param.words[0] = base->words[0];
    param.words[1] = base->words[1];
    param.words[2] = base->words[2];
    param.words[3] = reinterpret_cast<int>(item);
    param.words[4] = 0;
    param.words[5] = 0;
    param.words[6] = 0;
    param.words[7] = 0;
}

RawWindow *loadChildWindow(RawWindow *parent, const char *name, const RawWindowParam *base, int node) {
    char buffer[128];
    const PageDirectory *dir = reinterpret_cast<const PageDirectory *>(
        static_cast<unsigned char *>(parent->m_pageDirectory) + 8);
    PageTreeNode *entry = reinterpret_cast<PageTreeNode *>(node);
    if (!entry)
        entry = findInDir(dir, name);
    if (!entry)
        return 0;
    const ItemDef *item = reinterpret_cast<const ItemDef *>(
        reinterpret_cast<const PageResourcesBuilder *>(parent->m_resources)->findAnyItem(name));
    if (!item)
        return 0;
    char *className = stripUnderscoreSuffix(buffer, name);
    PageTreeNode *classEntry = 0;
    const ItemDef *classItem = 0;
    if (className) {
        classEntry = findInDir(dir, className);
        classItem = reinterpret_cast<const ItemDef *>(
            reinterpret_cast<const PageResourcesBuilder *>(parent->m_resources)->findAnyItem(className));
    }
    RawWindowParam param;
    initWindowParam(param, base, classItem ? classItem : item);
    RawWindow *window = RawClassRegistry::create(className ? className : name, &param);
    if (!window)
        window = RawClassRegistry::create(name, &param);
    if (!window)
        window = new RawWindow(&param);
    window->m_windowName = name;
    window->attachTo(parent);
    window->setAnchor(parent);
    parent->onChildAttached(window);
    PageTreeNode *children = classEntry ? classEntry : entry;
    for (int i = 0; i < children->childCount; ++i) {
        strcpy(buffer, name);
        strcat(buffer, "_focus");
        const char *childName = reinterpret_cast<const char *>(children->children[i]);
        if (strcmp(buffer, childName) == 0) {
            window->m_focusImage = childName;
        } else {
            const ItemDef *child = reinterpret_cast<const ItemDef *>(
                reinterpret_cast<const PageResourcesBuilder *>(parent->m_resources)->findAnyItem(childName));
            if (child) {
                RawWindowParam nested;
                initWindowParam(nested, base, child);
                loadChildWindow(window, childName, &nested, reinterpret_cast<int>(children->children[i]));
            }
        }
    }
    if (classItem) {
        const PanelLayout *layout = reinterpret_cast<const PanelLayout *>(classItem);
        const PanelLayout *original = reinterpret_cast<const PanelLayout *>(item);
        float dx = layout->x - original->x;
        float dy = layout->y - original->y;
        window->setLocalLeft(window->getLocalLeft() + dx);
        window->setLocalTop(window->getLocalTop() + dy);
        window->setWidthKeepLeft(layout->width);
        window->setHeightKeepTop(layout->height);
    }
    return window;
}

} // namespace gt2k_menu

extern "C" void rawWindowChildAttachedNoop(void) {
}

namespace gt2k_menu {

void setRawWindowChild(RawItemView *item, const char *name) {
    ResourceChild *ch = item->resources->hiddenChild(name);
    if (ch) {
        item->layoutDef = reinterpret_cast<const ItemDef *>(ch);
        refreshRawItemResource(item, 0, 0);
    }
}

// Reapplies the item's resource definition; its present size and place survive unless the
// caller wants the definition's.
void refreshRawItemResource(RawItemView *item, int keepSize, int keepPos) {
    int saved = item->visible;
    item->visible = 0;
    MenuSpring *px = &item->posX;
    MenuSpring *py = &item->posY;
    float x = px->position;
    float y = py->position;
    float w = item->width;
    float h = item->height;
    const ItemTextureArg *tex = findPageItemResourceTexture__FUiUi(item->resources, item->layoutDef);
    item->setResource(item->layoutDef, tex);
    if (item->def) {
        reinterpret_cast<ItemAlphaView *>(item)->applyAlphaFlag(static_cast<const ItemAlphaDef *>(item->def));
    }
    if (!keepPos) {
        px->setPosition(x);
        py->setPosition(y);
    }
    if (!keepSize) {
        item->width = w;
        item->height = h;
    }
    item->visible = saved;
}

void RawWindow::setImage(const char *name, int resize, int reposition) {
    MenuSpring &x = m_posX, &y = m_posY;
    float oldX = x.position, oldY = y.position;
    float width = m_scaleX, height = m_scaleY;
    bool visible = m_visible;
    const ItemDef *def = reinterpret_cast<const ItemDef *>(
        reinterpret_cast<const PageResourcesBuilder *>(m_resources)->findAnyItem(name));
    m_visible = 0;
    if (def) {
        const ItemTextureArg *texture = findPageItemResourceTexture__FUiUi(m_resources, def);
        reinterpret_cast<ItemState *>(this)->setResource(def, texture);
        if (m_def)
            reinterpret_cast<ItemAlphaView *>(this)->applyAlphaFlag(static_cast<const ItemAlphaDef *>(m_def));
    }
    if (!reposition) {
        m_posX.force = 0.0f;
        x.velocity = 0.0f;
        x.position = oldX;
        m_posY.force = 0.0f;
        y.velocity = 0.0f;
        y.position = oldY;
    }
    if (!resize) {
        m_scaleX = width;
        m_scaleY = height;
    }
    m_visible = visible;
}

struct RawWindowResourceView {
    unsigned int pad0;
    Object *nextSibling;
    Object *firstChild;
    unsigned char pad0c[0x100 - 0x0c];
    const PageResources *resources;
};

void applyRawWindowHiddenColors(RawWindow *window, const char *name) {
    const PageResources *res = reinterpret_cast<const RawWindowResourceView *>(window)->resources;
    const ResourceChild *child = res->hiddenChild(name);
    if (child) {
        initItemColors(reinterpret_cast<ItemState *>(window), reinterpret_cast<const ItemDef *>(child));
    }
}

} // namespace gt2k_menu

ee_u64 rawWindowShown(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 280);
}

namespace gt2k_menu {

int RawWindow::isHierarchyVisible() const {
    if (!*reinterpret_cast<const int *>(reinterpret_cast<const unsigned char *>(this) + 280)) {
        return 0;
    }
    const RawWindow *parent = dynamic_cast<RawWindow *>(m_parent);
    if (!parent) {
        return 1;
    }
    return parent->isHierarchyVisible();
}

} // namespace gt2k_menu

void setRawWindowShown(unsigned int param_0, unsigned int param_1) {
    *(unsigned int *)(unsigned char *)(param_0 + 280) = param_1;
    return;
}

namespace gt2k_menu {

static inline RawWindow *castRawWindow(Object *obj) {
    return dynamic_cast<RawWindow *>(obj);
}

} // namespace gt2k_menu

extern "C" gt2k_menu::RawWindow *findFocusTarget(gt2k_menu::RawWindow *root, const char *name) {
    gt2k_menu::RawWindow *child = gt2k_menu::castRawWindow(
        reinterpret_cast<gt2k_menu::RawWindowResourceView *>(root)->firstChild);
    while (child) {
        if (child->suffixNamed(name)) {
            return child;
        }
        gt2k_menu::RawWindow *found = findFocusTarget(child, name);
        if (found) {
            return found;
        }
        child = gt2k_menu::castRawWindow(
            reinterpret_cast<gt2k_menu::RawWindowResourceView *>(child)->nextSibling);
    }
    return 0;
}

extern "C" gt2k_menu::RawWindow *findChild(gt2k_menu::RawWindow *root, const char *name) {
    gt2k_menu::RawWindow *child = gt2k_menu::castRawWindow(
        reinterpret_cast<gt2k_menu::RawWindowResourceView *>(root)->firstChild);
    while (child) {
        if (child->named(name)) {
            return child;
        }
        gt2k_menu::RawWindow *found = findChild(child, name);
        if (found) {
            return found;
        }
        child = gt2k_menu::castRawWindow(
            reinterpret_cast<gt2k_menu::RawWindowResourceView *>(child)->nextSibling);
    }
    return 0;
}

namespace gt2k_menu {

const char *RawWindow::nameSuffix() const {
    const char *separator = strchr(m_windowName, '_');
    return separator ? separator + 1 : 0;
}

int RawWindow::named(const char *name) const {
    const char *current = m_windowName;
    return !strcmp(name, current);
}

int RawWindow::isWithinClass(const char *className) const {
    const RawWindow *win = this;
    while (strcmp(className, win->getClassName())) {
        Object *parent = win->m_parent;
        win = castRawWindow(parent);
        if (!win)
            return 0;
    }
    return 1;
}

int RawWindow::suffixNamed(const char *name) const {
    const char *suffix = nameSuffix();
    if (!suffix) {
        return 0;
    }
    return !strcmp(name, suffix);
}

int RawWindow::fieldNamed(const char *name) const {
    const char *field = *reinterpret_cast<const char * const *>(reinterpret_cast<const unsigned char *>(this) + 228);
    if (!field) {
        return 0;
    }
    return !strcmp(name, field);
}

RawWindow *createRawWindowWithChild(const char *className, const char *childName, const RawWindowParam *base, int a, int b, int c, int d) {
    const RawWindowParamFull *src = reinterpret_cast<const RawWindowParamFull *>(base);
    const ResourceChild *ch = src->child;
    if (childName) {
        ResourceChild *found = src->res->hiddenChild(childName);
        if (found) {
            ch = found;
        }
    }
    RawWindowParamFull param;
    param.field0 = src->field0;
    param.res = src->res;
    param.field8 = src->field8;
    param.child = ch;
    param.a = a;
    param.b = b;
    param.c = c;
    param.d = d;
    return RawClassRegistry::create(className, reinterpret_cast<const RawWindowParam *>(&param));
}

} // namespace gt2k_menu

void setWordField272(unsigned int param_0, unsigned int param_1) {
    *(unsigned int *)(unsigned char *)((unsigned int)param_0 + 272) = param_1;
    return;
}

ee_u64 rawWindowStateWord(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 272);
}

ee_u64 rawWindowActiveChild(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 372);
}

ee_u64 rawWindowParentPtr(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 396);
}

namespace gt2k_menu {

RawWindow *RawWindow::prevWindow() const {
    return dynamic_cast<RawWindow *>(m_nextSibling);
}

RawWindow *RawWindow::nextWindow() const {
    return dynamic_cast<RawWindow *>(m_firstChild);
}

RawWindow *RawWindow::parentWindow() const {
    return dynamic_cast<RawWindow *>(m_parent);
}

} // namespace gt2k_menu

void setRawWindowClipFlags(unsigned int param_0, unsigned int param_1) {
    *(unsigned int *)(unsigned char *)(param_0 + 284) = param_1;
    return;
}

namespace gt2k_menu {

void RawWindow::changeImage(const char *name) {
    setImage(name, 1, 0);
}

} // namespace gt2k_menu

void setWordField268(unsigned int param_0, unsigned int param_1) {
    *(unsigned int *)(unsigned char *)((unsigned int)param_0 + 268) = param_1;
    return;
}

ee_u64 rawWindowEventMask(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 268);
}

ee_u64 rawWindowFocusOrder(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 264);
}

namespace gt2k_menu {

void RawWindow::setY(float y) {
    m_posY.setPosition(y);
}

void RawWindow::setX(float x) {
    m_posX.setPosition(x);
}

} // namespace gt2k_menu

float rawWindowHeight(unsigned int param_0) {
    return *(float *)(unsigned char *)(param_0 + 60);
}

float rawWindowWidth(unsigned int param_0) {
    return *(float *)(unsigned char *)(param_0 + 56);
}

float rawWindowPosY(unsigned int param_0) {
    return *(float *)(unsigned char *)(param_0 + 52);
}

float rawWindowPosX(unsigned int param_0) {
    return *(float *)(unsigned char *)(param_0 + 40);
}

void setRawWindowTag(unsigned int param_0, unsigned int param_1) {
    *(unsigned int *)(unsigned char *)(param_0 + 368) = param_1;
    return;
}

ee_u64 rawWindowUserFlags(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 352);
}

void setRawWindowUserFlags(unsigned int param_0, unsigned int param_1) {
    *(unsigned int *)(unsigned char *)(param_0 + 352) = param_1;
    return;
}

ee_u64 rawWindowUserParam(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 356);
}

void setRawWindowDrawPriority(unsigned int param_0, unsigned int param_1) {
    *(unsigned int *)(unsigned char *)(param_0 + 380) = param_1;
    return;
}

float rawWindowClipHeight(unsigned int param_0) {
    return *(float *)(unsigned char *)(param_0 + 392);
}

float rawWindowClipWidth(unsigned int param_0) {
    return *(float *)(unsigned char *)(param_0 + 388);
}
