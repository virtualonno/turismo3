#include "core/graphics/pgl.h"
#include "core/graphics/surface.h"
#include "core/menu/interrupt_lock.h"
#include "core/menu/menu_spring.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
// The car model uses the same linkage name for an unrelated activity accessor.
#define getRoot getRenderRoot
#include "core/menu/render_base.h"
#undef getRoot
#include "core/race/transition_object.h"
#include "core/system/video_mode.h"

extern "C" void pglLoadIdentity();
extern "C" void setHudDrawMode(int mask);
extern void setGameObject(GameObject *object);
extern void setLoggerRenderSurface(unsigned int surface, unsigned int param);

namespace gt2k_menu {

extern void syncMenuFrame();
extern void endMenuOrthoSetup();
extern void resetClipRect();
extern int g_loggerRenderFlagA;
extern int g_loggerRenderFlagB;
extern int g_menuRenderBlocked;
extern float g_clipScale;
extern float g_textX;
extern float g_textY;

int RenderBase::s_waitThreadId = -1;

RenderBase::RenderBase() : m_paused(0), m_fadeEnabled(0), m_fadeMode(0), m_fadeFlag(1), m_visible(1), m_clearMode(0), m_clearArg(0), m_fadeColor(0), m_zoomSpring(1.0f), m_targetZoom(1.0f) {
}

void RenderBase::initRoot() {
    setGameObject(this);
}

void RenderBase::termRoot() {
    if (m_clearMode) {
#if TRANSITION_HAS_MODE
        startTransition(m_clearArg, 1);
#else
        startTransition(m_clearArg);
#endif
    } else {
        setGameObject(0);
    }
    m_root.clear();
}

// Wakes the thread that sleepSeconds put to sleep.
void RenderBase::onWaitTimer(void *) {
    int enabled = disableInterrupts();
    int thread = s_waitThreadId;
    s_waitThreadId = -1;
    if (enabled) {
        EI();
    }
    if (thread != -1) {
        WakeupThread(thread);
    }
}

void RenderBase::sleepSeconds(float seconds) {
    Timer *timer = new Timer(onWaitTimer, this, static_cast<int>(seconds * VideoFrameRate));
    timer->attachTo(&m_root);
    s_waitThreadId = GetThreadId();
    SleepThread();
}

void RenderBase::beginRender(Surface *context) {
    pglField(1);
    context->bindDraw();
    setLoggerRenderSurface(reinterpret_cast<unsigned int>(context), reinterpret_cast<unsigned int>(context));
    if (g_loggerRenderFlagA) {
        pglClearColor(g_loggerRenderFlagB);
        setHudDrawMode(1);
    }
    resetClipRect();
    pglMatrixMode(1);
    pglLoadIdentity();
    pglOrtho(0.0f, 640.0f, 448.0f, 0.0f, 0.0f, 100.0f);
    MenuSpring *spring = &m_zoomSpring;
    spring->force += (m_targetZoom - spring->position) * 80.0f;
    spring->step(10.0f);
    if (spring->position > 2.0f) {
        spring->velocity = 0.0f;
        spring->position = 2.0f;
    }
    if (spring->position < 1.0f) {
        spring->velocity = 0.0f;
        spring->position = 1.0f;
    }
    float zoom = spring->position;
    g_clipScale = zoom;
    g_textX = 320.0f / zoom + -320.0f;
    g_textY = 224.0f / zoom + -224.0f;
    syncMenuFrame();
    pglMatrixMode(0);
    pglLoadIdentity();
    pglDisable(4);
    pglDisable(6);
    pglDisable(5);
    pglDisable(3);
    pglDisable(15);
    pglEnable(12);
    pglBlendFunc(1, 1, 1, 1);
    pglTexParameter(0, 1);
    pglTexParameter(1, 0);
    pglAlphaFunc(68, 1.0f);
    endMenuOrthoSetup();
}

void RenderBase::endRender(Surface *) {
    if (m_fadeEnabled) {
        pglDisable(6);
        pglDisable(4);
        pglColor(m_fadeColor);
        pglFillRect(0, 0, 640, VideoHeight);
    }
}

void RenderBase::update() {
    if (!m_paused) {
        m_root.onUpdate();
    }
}

void RenderBase::draw(RenderContext *context) {
    if (!g_menuRenderBlocked && m_visible) {
        beginRender(reinterpret_cast<Surface *>(context));
        m_root.onDraw();
        endRender(reinterpret_cast<Surface *>(context));
    }
}

} // namespace gt2k_menu
