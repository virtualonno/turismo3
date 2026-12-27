#ifndef GT3_CORE_MENU_RENDER_BASE_H
#define GT3_CORE_MENU_RENDER_BASE_H

#include "core/menu/object.h"
#include "core/menu/menu_spring.h"
#include "core/race/game_object.h"

class Surface;

namespace gt2k_menu {

class RenderBase;
void initMenuGraphicsRoot(RenderBase *render);

class RenderBase : public GameObject {
public:
    RootObject m_root;
    int m_paused;
    int m_fadeEnabled;
    int m_fadeMode;
    int m_fadeFlag;
    int m_visible;
    bool m_clearMode;
    bool m_clearArg;
    int m_fadeColor;
    MenuSpring m_zoomSpring;
    float m_targetZoom;

protected:
    static int s_waitThreadId;
    static void onWaitTimer(void *arg);

public:
    RenderBase();

    void initRoot();
    void termRoot();
    void sleepSeconds(float seconds);
    void beginRender(Surface *context);
    void endRender(Surface *context);

    virtual void update();
    virtual void draw(RenderContext *context);

    void setPaused(int paused) { m_paused = paused; }
    int isPaused() const { return m_paused; }
    void setFadeEnabled(int enabled) { m_fadeEnabled = enabled; }
    void setFadeColor(int color) { m_fadeColor = color; }
    void setTargetZoom(float zoom) { m_targetZoom = zoom; }
    void setFadeMode(int mode, unsigned long flag) {
        m_fadeMode = mode;
        m_fadeFlag = (flag != 0);
    }
    void setClearMode(bool mode, bool arg) {
        m_clearMode = mode;
        m_clearArg = arg;
    }
    void setVisible(int visible) { m_visible = visible; }
    RootObject *getRoot() { return &m_root; }
};

extern "C" void destroyGameObjectSubobject(void *, int) __asm__("_$_10GameObject");

// Non-polymorphic storage matching a RenderBase base subobject without emitting
// synthetic derived typeinfo for translation units that only declare its ctor.
struct RenderBaseSubobject {
    struct BaseHead {
        void *vptr;
        ~BaseHead() { destroyGameObjectSubobject(this, 0); }
    } gameObject;
    RootObject m_root;
    unsigned char renderTail[sizeof(RenderBase) - sizeof(BaseHead) - sizeof(RootObject)];

    RenderBase *asRenderBase() { return reinterpret_cast<RenderBase *>(this); }
};

} // namespace gt2k_menu

#endif
