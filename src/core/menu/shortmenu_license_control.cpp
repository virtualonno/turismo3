#include "core/menu/operator_base.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#include "core/system/unit_arena.h"
extern UnitArena<64> raceModelArena;
#include "core/race/race_camera_base.h"
#include "core/hud/race_display_types.h"
#include "core/hud/race_hud_types.h"
#include "core/menu/operator_list.h"
#include "core/race/race_menu_button.h"
#include "core/race/race_pause.h"
#include "core/race/replay_pause.h"
#include "core/race/result_bars.h"
#include "core/menu/smart_index_double_range.h"
#include "core/menu/shortmenu_control_type.h"
#include "core/graphics/pgl.h"
#include "core/graphics/pgl_matrix.h"
#include "core/graphics/surface.h"
#include "core/menu/menu_se.h"
#include "core/menu/object.h"
#include "core/menu/page_manager.h"
#include "core/menu/records_navigation.h"
#include "core/menu/shortmenu_license.h"
#include "core/menu/shortmenu_page.h"
#include "core/system/video_mode.h"
#include "core/system/virtual_slot.h"
#include "gt3/edition.h"
#include <new>
#include "core/menu/menu_vtable_slots.h"

extern void setGameObject(GameObject *object);
extern void advanceGarageRandom(int count);
extern "C" int takeRaceRestartSignal__FPv(void *target);
extern void allocShortmenuHeap(void *memory, int size);
extern void freeShortmenuHeap();

namespace gameAudio {

void stopPlayback();

} // namespace gameAudio

extern "C" {
void updateControl(void *ptr);
void unregisterControllers__Q29gt2k_menu11ControlBase(void *page);
void onRenderStop__Q29gt2k_menu22ShortmenuLicenseRender(void *sub);
void destroyControlBase(void *object, int flags) __asm__("_$_Q29gt2k_menu11ControlBase");
void destroyRootObject(void *object, int flags) __asm__("_$_Q29gt2k_menu10RootObject");
void destroyGameObject(void *object, int flags) __asm__("_$_10GameObject");
void *rtti_tf_ControlBase() __asm__("__tfQ29gt2k_menu11ControlBase");
extern int rtti_ti_ControlBase[2] __asm__("__tiQ29gt2k_menu11ControlBase");
void *rtti_tf_RenderBase() __asm__("__tfQ29gt2k_menu10RenderBase");
extern int rtti_ti_RenderBase[3] __asm__("__tiQ29gt2k_menu10RenderBase");
void slot_tf_ShortmenuLicenseControl() __asm__("__tfQ29gt2k_menu23ShortmenuLicenseControl");
void slot_dtor_ShortmenuLicenseControl() __asm__("destroyShortmenuLicenseControl__9gt2k_menuPvi");
void slot_tf_ShortmenuLicenseRender() __asm__("__tfQ29gt2k_menu22ShortmenuLicenseRender");
void slot_dtor_ShortmenuLicenseRender() __asm__("destroyShortmenuLicenseRender__9gt2k_menuPvi");
void slot_update_ShortmenuLicenseRender() __asm__("updateShortmenuLicenseRoot__9gt2k_menuPv");
void slot_draw_ShortmenuLicenseRender() __asm__("draw__Q29gt2k_menu22ShortmenuLicenseRenderP13RenderContext");
}

extern "C" const VirtualSlot vtable_ShortmenuLicenseControl[3] __asm__("_vt$Q29gt2k_menu23ShortmenuLicenseControl") = {
    VIRTUAL_SLOT(tf_ShortmenuLicenseControl),
    VIRTUAL_SLOT(dtor_ShortmenuLicenseControl),
    VIRTUAL_SLOT(onUpdate_ControlBase),
};

extern "C" const VirtualSlot vtable_ShortmenuLicenseRender[5] __asm__("_vt$Q29gt2k_menu22ShortmenuLicenseRender") = {
    VIRTUAL_SLOT(tf_ShortmenuLicenseRender),
    VIRTUAL_SLOT(dtor_ShortmenuLicenseRender),
    VIRTUAL_SLOT(update_ShortmenuLicenseRender),
    VIRTUAL_SLOT(draw_ShortmenuLicenseRender),
    VIRTUAL_SLOT(v04_GameObject),
};

__asm__(".comm __tiQ29gt2k_menu23ShortmenuLicenseControl,12,8");

extern "C" { extern int rtti_ti_ShortmenuLicenseControl[3] __asm__("__tiQ29gt2k_menu23ShortmenuLicenseControl"); }
__asm__(".comm __tiQ29gt2k_menu22ShortmenuLicenseRender,12,8");

extern "C" { extern int rtti_ti_ShortmenuLicenseRender[3] __asm__("__tiQ29gt2k_menu22ShortmenuLicenseRender"); }

namespace gt2k_menu {

extern void finishShortmenuLicense(unsigned char *control);
extern void initLoggerRender();
extern int loadControlPage(void *ptr, const void *file);
extern void unloadControlPage(void *ptr);
extern int g_loggerRenderFlagA;
extern int g_loggerRenderFlagB;
extern PageBinding g_shortmenuBindings[];
extern int licenseBindingCount;
extern PageEvent g_shortmenuEvents[];
extern int g_shortmenuEventCount;
extern PageRecord g_shortmenuRecords[];
extern int g_shortmenuRecordCount;

struct ShortmenuLicenseRenderInit {
    RenderBase base;
    int field58;
    int field5c;

    ShortmenuLicenseRenderInit();
};

ShortmenuLicenseRenderInit::ShortmenuLicenseRenderInit()
    : base(), field5c(1), field58(0) {
    *reinterpret_cast<const VirtualSlot **>(this) = vtable_ShortmenuLicenseRender;
}

void ShortmenuLicenseRender::onRenderStart() {
    initRoot();
}

void ShortmenuLicenseRender::onRenderStop() {
    termRoot();
}

void updateShortmenuLicenseRoot(void *render) {
    reinterpret_cast<RootObject *>(reinterpret_cast<unsigned char *>(render) + 4)->RootObject::onUpdate();
}

void ShortmenuLicenseRender::draw(RenderContext *context) {
    if (m_renderPaused) {
        return;
    }
    g_loggerRenderFlagA = 0;
    g_loggerRenderFlagB = 0;
    if (m_target) {
        m_target->m_overlay = 0;
        if (m_target->m_active) {
            pglPushAttrib(0x8c7);
            pglMatrixMode(1);
            pglPushMatrix();
            pglMatrixMode(0);
            pglPushMatrix();
            Surface window;
            window = *reinterpret_cast<Surface *>(context);
            window.setViewport(32, ShortmenuLicenseWindowTop, 280, ShortmenuLicenseWindowHeight);
            ShortmenuLicenseView *view = &m_target->m_view;
            float scale = 1.3f;
            view->x = 80.0f;
            view->y = 10.0f * VIDEO_VERTICAL_SCALE;
            view->width = 120.0f;
            view->height = 32.0f * VIDEO_VERTICAL_SCALE;
            view->scale = scale;
            m_target->render(&window, 0, 1.0f);
            pglPopAttrib();
            pglMatrixMode(1);
            pglPopMatrix();
            pglMatrixMode(0);
            pglPopMatrix();
        }
    }
    RenderBase::draw(context);
}

void ShortmenuLicenseRender::setTarget(ShortmenuLicenseTarget *target) {
    m_target = target;
}

void ShortmenuLicenseRender::clearTarget() {
    m_target = 0;
}

ShortmenuLicenseControl::ShortmenuLicenseControl() : m_panel(this) {
    m_heap = 0;
    m_param = 0;
    m_mode = 2;
}

void ShortmenuLicensePageOps::allocHeap(void *ptr, int size) {
    if (heap != 0) {
        freeShortmenuHeap();
    }
    heap = ptr;
    allocShortmenuHeap(ptr, size);
}

void ShortmenuLicenseControl::releaseHeap() {
    freeShortmenuHeap();
    m_heap = 0;
}

void ShortmenuLicenseControl::initPanel(void *arg) {
    PageManager *panel = reinterpret_cast<PageManager *>(&m_panel);
    panel->reset(m_render.getRoot(), 0);
    loadControlPage(panel, arg);
    panel->setBindingsInline(g_shortmenuBindings, licenseBindingCount, this);
}

void ShortmenuLicensePageOps::releasePage() {
    void *ctrl = &pages;
    updateControl(ctrl);
    unloadControlPage(ctrl);
}

void ShortmenuLicenseControl::start() {
    initLoggerRender();
    registerControllers();
    onUpdate();
    m_render.onRenderStart();
    m_render.setClearMode(1, 0);
    PageManager *panel = reinterpret_cast<PageManager *>(&m_panel);
    panel->setEventsInline(g_shortmenuEvents, g_shortmenuEventCount, this);
    panel->setRecordsInline(g_shortmenuRecords, g_shortmenuRecordCount, reinterpret_cast<int>(this));
    g_loggerRenderFlagA = 0;
    g_loggerRenderFlagB = 0;
}

void finishShortmenuLicense(unsigned char *control) {
    updateControl(control + 0x2f0);
    setPageMode(2);
    onRenderStop__Q29gt2k_menu22ShortmenuLicenseRender(control + 0x290);
    unregisterControllers__Q29gt2k_menu11ControlBase(control);
}

void ShortmenuLicenseControl::run() {
    RecordsNavigation *nav = reinterpret_cast<RecordsNavigation *>(&m_panel);
    nav->enter(0);
    playMenuSe(m_soundId, 0, 1);
    if (m_param) {
        nav->push(0);
        nav->open(reinterpret_cast<const char *>(m_param), 0);
        nav->enter(0);
    }
    m_render.m_renderPaused = 0;
    while (!m_panel.m_done) {
        nav->update();
        updateTarget();
        onUpdate();
        // JP has no garage random stream to advance.
#if GT3_GARAGE_RANDOM_STREAM
        advanceGarageRandom(1);
#endif
    }
    setPageMode(2);
    setGameObject(0);
    setPageMode(2);
    gameAudio::stopPlayback();
}

void ShortmenuLicenseControl::updateTarget() {
    ShortmenuLicenseTarget *target = m_render.m_target;
    if (!target) {
        return;
    }
    target->m_active = 0;
    target->onTargetUpdate();
    if (takeRaceRestartSignal__FPv(target) == 1) {
        target->onTargetFinish();
        target->setTargetMode(m_mode);
    }
    target->m_active = 1;
}

void ShortmenuLicenseControl::execute(void *pageName, void *flag) {
    ShortmenuLicenseRender &render = m_render;
    render.m_renderPaused = 1;
    render.m_target->setTargetMode(m_mode);
    render.m_target->onTargetUpdate();
    start();
    reinterpret_cast<RecordsNavigation *>(&m_panel)->open(reinterpret_cast<const char *>(pageName), reinterpret_cast<int>(flag));
    run();
    finishShortmenuLicense(reinterpret_cast<unsigned char *>(this));
    render.m_target->onTargetFinish();
}

} // namespace gt2k_menu

extern "C" void *rtti_tf_ShortmenuLicenseControl() __asm__("__tfQ29gt2k_menu23ShortmenuLicenseControl");
extern "C" void *rtti_tf_ShortmenuLicenseControl() {
    if (!rtti_ti_ShortmenuLicenseControl[0]) {
        rtti_tf_ControlBase();
        __rtti_si(rtti_ti_ShortmenuLicenseControl, "Q29gt2k_menu23ShortmenuLicenseControl", rtti_ti_ControlBase);
    }
    return rtti_ti_ShortmenuLicenseControl;
}

namespace gt2k_menu {

void destroyShortmenuLicenseControl(void *control, int flags) {
    unsigned char *base = reinterpret_cast<unsigned char *>(control);
    destroyRootObject(base + 0x294, 2);
    destroyGameObject(base + 0x290, 2);
    destroyControlBase(base, flags);
}

ShortmenuLicenseTarget *ShortmenuLicenseRender::getTarget() const {
    return m_target;
}

int ShortmenuLicenseRender::getPaused() const {
    return m_renderPaused;
}

void ShortmenuLicenseRender::setPaused(int paused) {
    m_renderPaused = paused;
}

} // namespace gt2k_menu

extern "C" void *rtti_tf_ShortmenuLicenseRender() __asm__("__tfQ29gt2k_menu22ShortmenuLicenseRender");
extern "C" void *rtti_tf_ShortmenuLicenseRender() {
    if (!rtti_ti_ShortmenuLicenseRender[0]) {
        rtti_tf_RenderBase();
        __rtti_si(rtti_ti_ShortmenuLicenseRender, "Q29gt2k_menu22ShortmenuLicenseRender", rtti_ti_RenderBase);
    }
    return rtti_ti_ShortmenuLicenseRender;
}

namespace gt2k_menu {

void destroyShortmenuLicenseRender(void *render, int flags) {
    unsigned char *base = reinterpret_cast<unsigned char *>(render);
    destroyRootObject(base + 4, 2);
    destroyGameObject(base, flags);
}

} // namespace gt2k_menu
