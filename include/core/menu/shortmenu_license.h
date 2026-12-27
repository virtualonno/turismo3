#ifndef GT3_CORE_MENU_SHORTMENU_LICENSE_H
#define GT3_CORE_MENU_SHORTMENU_LICENSE_H

#include "core/menu/control_base.h"
#include "core/menu/render_base.h"
#include "gt3/edition_manifest.h"

namespace gt2k_menu {

class ShortmenuLicenseTargetBase {
public:
    virtual ~ShortmenuLicenseTargetBase();
    virtual void onTargetUpdate();
    virtual void slot3();
    virtual void slot4();
    virtual void slot5();
    virtual void slot6();
    virtual void slot7();
    virtual void slot8();
    virtual void setTargetMode(int mode);
    virtual void slot10();
    virtual void slot11();
    virtual void slot12();
    virtual void slot13();
    virtual void slot14();
    virtual void slot15();
    virtual void slot16();
    virtual void slot17();
    virtual void slot18();
    virtual void slot19();
    virtual void slot20();
    virtual void slot21();
    virtual void slot22();
    virtual void slot23();
    virtual void slot24();
    virtual void slot25();
    virtual void slot26();
    virtual void slot27();
    virtual void slot28();
    virtual void slot29();
    virtual void slot30();
    virtual void slot31();
    virtual void slot32();
    virtual void slot33();
    virtual void slot34();
    virtual void slot35();
    virtual void onTargetFinish();
    virtual void slot37();
    virtual void slot38();
    virtual void slot39();
    virtual void slot40();
    virtual void slot41();
    virtual void slot42();
    virtual void slot43();
    virtual void slot44();
    virtual void slot45();
    virtual void slot46();
    virtual void slot47();
    virtual void render(void *surface, int flag, float alpha);
};

// Where the instrument readout goes when the run is shown inside a window.
#if GT3_PAL_VIDEO
enum { ShortmenuLicenseWindowTop = 66, ShortmenuLicenseWindowHeight = 242 };
#else
enum { ShortmenuLicenseWindowTop = 58, ShortmenuLicenseWindowHeight = 210 };
#endif

struct ShortmenuLicenseView {
    float x;
    float y;
    float width;
    float height;
    float scale;
};

class ShortmenuLicenseTarget : public ShortmenuLicenseTargetBase {
public:
    unsigned char m_beforeActive[0x8000 + 6028 - sizeof(void *)];
    int m_active;
    unsigned char m_beforeView[0xc6f4 - 0x8000 - 6028 - 4];
    ShortmenuLicenseView m_view;
    unsigned char m_beforeOverlay[GT3_SELECT_EDITION(0x20000 + 6052, 0x18000 + 14200, 0x20000 + 7072) - 0xc6f4 - 20];
    void *m_overlay;

    virtual void onTargetUpdate();
    int checkReady();
};

class ShortmenuLicenseRender : public RenderBase {
    friend class ShortmenuLicenseControl;
protected:
    ShortmenuLicenseTarget *m_target;
    int m_renderPaused;

public:
    ShortmenuLicenseRender() __asm__("__Q29gt2k_menu26ShortmenuLicenseRenderInit");
    void onRenderStart();
    void onRenderStop();
    virtual void update();
    virtual void draw(RenderContext *context);

    void setTarget(ShortmenuLicenseTarget *target);
    void clearTarget();
    ShortmenuLicenseTarget *getTarget() const;
    int getPaused() const;
    void setPaused(int paused);
};

class ShortmenuLicensePanel {
public:
    int m_done;
    unsigned char m_panelBody[0xb00 - 4];
    void *m_initCallback;
    int m_initArg;
    void *m_owner;
    unsigned char m_callbackGap[0xb18 - 0xb0c];
    void *m_startCallback;
    int m_startArg;
    void *m_startOwner;
    unsigned char m_panelTail[0xe4c - 0x2f0 - 0xb24];

    void setBindingsInline(void *entries, int count, void *owner) {
        m_initCallback = entries;
        m_initArg = count;
        m_owner = owner;
    }
    void setCallbacksInline(void *entries, int count, void *owner) {
        m_startCallback = entries;
        m_startArg = count;
        m_startOwner = owner;
    }

    ShortmenuLicensePanel(void *owner) __asm__("__Q29gt2k_menu11PageManagerPv");
    void init(RootObject *root, int flags);
    void term();
    void setArg(void *arg);
    void release();
    void open(void *arg1, void *arg2);
    void clear(int arg);
    void close(int arg);
    void step();
};

class ShortmenuLicenseControl : public ControlBase {
protected:
    void *m_heap;
    ShortmenuLicenseRender m_render;
    ShortmenuLicensePanel m_panel;
    int m_param;
    int m_soundId;
    int m_mode;

public:
    ShortmenuLicenseControl();
    virtual ~ShortmenuLicenseControl();

    void releaseHeap();
    void initPanel(void *arg);
    void start();
    void run();
    void updateTarget();
    void execute(void *arg1, void *arg2);
};

} // namespace gt2k_menu

#endif
