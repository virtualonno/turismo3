#ifndef GT3_CORE_MENU_RAW_FACTORY_TYPES_H
#define GT3_CORE_MENU_RAW_FACTORY_TYPES_H

#include "core/menu/object.h"

namespace gt2k_menu {

class RawWindow;
class RawAnimScroll;
class RawList;

struct RawWindowOwner;

struct RawWindowParam {
    int words[8];

    const RawWindowOwner *owner() const { return reinterpret_cast<const RawWindowOwner *const &>(words[0]); }
    unsigned int *resources() const { return reinterpret_cast<unsigned int *const &>(words[1]); }
    const ItemDef *def() const { return reinterpret_cast<const ItemDef *const &>(words[3]); }
};

struct RawEvent {
    unsigned char pad[232];
    int active;
};

struct RawScrollRange {
    float minVal;
    float maxVal;
    float page;
    float step;
    float pos;

    RawScrollRange();
};

typedef RawWindow *(*RawWidgetCreateFn)(const RawWindowParam *);

struct RawClassDesc {
    const char *name;
    RawWidgetCreateFn createFn;
};

class RawClassRegistry {
    static RawClassRegistry *s_head;
    RawClassRegistry *m_next;
    const RawClassDesc *m_desc;

public:
    explicit RawClassRegistry(const RawClassDesc *desc);
    ~RawClassRegistry();

    static RawClassRegistry *find(const char *name);
    static RawWindow *create(const char *name, const RawWindowParam *param);
};

class RawWindow : public Item {
protected:
    friend RawWindow *loadChildWindow(RawWindow *, const char *, const RawWindowParam *, int);
    unsigned int *m_resources;
    void *m_pageDirectory;
    const ItemDef *m_windowDef;
    const ItemDef *m_layoutDef;
    const char *m_windowName;
    int m_ignoreParentClip;
    int m_shown;
    int m_clipChildren;
    float m_baseColors[4][4];
    const char *m_focusImage;
    int m_focus;
    float m_brightness;
    float m_windowAlpha;
    int m_windowFlag;
    int m_windowState;
    int m_windowReserved;
    unsigned char m_beforeScroll[384 - 380];
    RawAnimScroll *m_animation;
    float m_shiftX, m_shiftY;
    int m_shiftReserved;
    unsigned char m_windowTail[416 - 400];
    int m_clipVisible;
    unsigned char m_afterClip[484 - 420];

public:
    explicit RawWindow(const RawWindowParam *param);
    virtual ~RawWindow();
    virtual void onUpdate() __asm__("onUpdate__Q29gt2k_menu14RawWindowWave4");
    virtual void onDraw() __asm__("drawClipped__Q29gt2k_menu13RawWindowClip");
    virtual void onEvent() __asm__("rawWindowShown__FUi");

    static const char *s_className;
    virtual const char *getClassName() const;
    virtual void onRawSlot10()
        __asm__("rawWindowSlot10Noop");
    virtual void onRawSlot11()
        __asm__("rawWindowSlot11Noop");
    virtual void onRawSlot12()
        __asm__("rawWindowSlot12Noop");
    virtual void onRawSlot13()
        __asm__("rawWindowDrawThunk__9gt2k_menuPQ29gt2k_menu4Item");
    virtual void onRawSlot14()
        __asm__("drawDebugBounds__Q29gt2k_menu9RawWindow");
    virtual void onRawSlot15(int state)
        __asm__("setActiveFlag__Q29gt2k_menu15RawWindowActivei");
    virtual void onRawSlot16()
        __asm__("dispatchKeyEvent__Q29gt2k_menu9RawWindow");
    virtual int onKeyEvent(RawEvent *event);
    virtual int onNotify(RawWindow *sender, int message, int arg);
    virtual void onRawSlot19()
        __asm__("relayNotify__Q29gt2k_menu14RawWindowWave4PQ29gt2k_menu9RawWindowT1ii");
    virtual int postNotify(int message, int arg)
        __asm__("dispatchNotify__Q29gt2k_menu14RawWindowWave4ii");
    virtual void onRawStateChange(int focus)
        __asm__("setFocusTree__Q29gt2k_menu14RawWindowWave4i");
    virtual void setFocus(int focus);
    virtual void onChildAttached(RawWindow *child)
        __asm__("rawWindowChildAttachedNoop");
    virtual void setVisible(int visible)
        __asm__("setRawWindowShown__FUiUi");

    inline int hasFocus() const;
    inline const char *focusImage() const;
    inline int windowState() const;

    const char *nameSuffix() const;
    int named(const char *name) const;
    void changeImage(const char *name);
    void setX(float x);
    void setY(float y);
    float getScrollX() const;
    float getScrollY() const;
    void setScrollX(float x);
    void setScrollY(float y);
    void setFocusImage(const char *name);
    void setImage(const char *name, int a, int b);
    int isActive();
    int dispatchKeyEvent();
    int isHierarchyVisible() const;
    int suffixNamed(const char *name) const;
    int isWithinClass(const char *className) const;
    int fieldNamed(const char *name) const;
    float getHalfWidth() const;
    float getHalfHeight() const;
    float getLocalLeft() const;
    float getLocalTop() const;
    float getGlobalLeft() const;
    float getGlobalTop() const;
    void setLocalLeft(float x);
    void setLocalTop(float y);
    void setWidthKeepLeft(float w);
    void setHeightKeepTop(float h);
    void setAnchor(RawWindow *anchor);
    void propagateShiftFromRoot();
    void propagateShift();
    void drawDebugBounds();
    RawWindow *prevWindow() const;
    RawWindow *nextWindow() const;
    RawWindow *parentWindow() const;

    static RawWindow *create(int a0, int a1, int a2, int a3, int a4, int a5, int a6, int a7);
    static RawWindow *create(const RawWindowParam *param);
    static bool checkParam(const RawWindowParam *param);
};

class RawScrollBar : public RawWindow {
protected:
    RawScrollRange m_range;
    int m_scrollField0;
    int m_scrollField1;
    int m_scrollField2;

public:
    explicit RawScrollBar(const RawWindowParam *param);
    virtual ~RawScrollBar();

    static const char *s_className;
    virtual const char *getClassName() const;
    static RawScrollBar *create(int a0, int a1, int a2, int a3, int a4, int a5, int a6, int a7);
    static RawScrollBar *create(const RawWindowParam *param);
    static bool checkParam(const RawWindowParam *param);
};

} // namespace gt2k_menu

#include "core/menu/raw_list_types.h"

namespace gt2k_menu {

class RawCheckBox : public RawListItem {
protected:
    int m_focus;
    int m_checked;
    const char *m_icons[2][2];
    friend class PlayMusicBox;

public:
    explicit RawCheckBox(const RawWindowParam *param);
    virtual ~RawCheckBox();

    static const char *s_className;
    virtual const char *getClassName() const;
    virtual int onKeyEvent(RawEvent *event);
    virtual int onNotify(RawWindow *sender, int message, int arg);
    virtual void onRawStateChange(int focus)
        __asm__("setFocus__Q29gt2k_menu11RawCheckBoxi");
    virtual void setChecked(int checked);
    virtual void toggle();
    virtual void updateImage();

    int isChecked() const;

    static RawCheckBox *create(int a0, int a1, int a2, int a3, int a4, int a5, int a6, int a7);
    static RawCheckBox *create(const RawWindowParam *param);
    static bool checkParam(const RawWindowParam *param);
};

class RawLabel : public RawListItem {
public:
    explicit RawLabel(const RawWindowParam *param);
    virtual ~RawLabel();

    static const char *s_className;
    virtual const char *getClassName() const;
    static RawLabel *create(int a0, int a1, int a2, int a3, int a4, int a5, int a6, int a7);
    static RawLabel *create(const RawWindowParam *param);
    static bool checkParam(const RawWindowParam *param);
};

} // namespace gt2k_menu

#endif
