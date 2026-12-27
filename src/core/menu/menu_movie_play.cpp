#include <new>
#include "core/graphics/pgl.h"
#include "core/menu/movie_control.h"
#include "core/menu/mpeg_image_ops.h"
#include "core/menu/mpeg_surface.h"
#include "core/system/pdistd_heap.h"
#include "core/system/video_mode.h"
#include "core/system/virtual_slot.h"
#include "gt3/edition.h"
#include "gt3/edition_manifest.h"
#include "core/menu/operator_base.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#include "core/menu/records_menu_arg_type.h"
#include "core/garage/reguration_result.h"
#include "core/system/unit_arena_64.h"
#include "core/menu/operator_list.h"
#include "core/menu/menu_vtable_slots.h"

extern "C" {
int setPageMode(int);
void playPageMovie(MpegSurface *, const void *);
void destroyItemBase(void *object, int flags) __asm__("_$_Q29gt2k_menu4Item");
void destroyMpegImage(void *object, int flags) __asm__("_$_Q29gt2k_menu9MpegImage");
void destroyRootObject(void *object, int flags) __asm__("_$_Q29gt2k_menu10RootObject");
void destroyGameObject(void *object, int flags) __asm__("_$_10GameObject");
void destroyControlBase(void *object, int flags) __asm__("_$_Q29gt2k_menu11ControlBase");
void *rtti_tf_ControlBase() __asm__("__tfQ29gt2k_menu11ControlBase");
extern int rtti_ti_ControlBase[2] __asm__("__tiQ29gt2k_menu11ControlBase");
void *rtti_tf_RenderBase() __asm__("__tfQ29gt2k_menu10RenderBase");
extern int rtti_ti_RenderBase[3] __asm__("__tiQ29gt2k_menu10RenderBase");
void slot_tf_MovieControl() __asm__("__tfQ29gt2k_menu12MovieControl");
void slot_dtor_MovieControl() __asm__("_$_Q29gt2k_menu12MovieControl");
void slot_tf_MovieRender() __asm__("__tfQ29gt2k_menu11MovieRender");
void slot_dtor_MovieRender() __asm__("_$_Q29gt2k_menu11MovieRender");
void slot_update_MovieRender() __asm__("update__Q29gt2k_menu11MovieRender");
void slot_draw_MovieRender() __asm__("draw__Q29gt2k_menu11MovieRenderP7Surface");
}

void allocShortmenuHeap(void *memory, int size);
void freeShortmenuHeap();
void setGameObject(GameObject *object);
extern void loadGtmodeRenderAssets(const char *arg);

namespace gt2k_menu {

extern MpegSurface g_mpegSurface;
void initLoggerRender();

struct MovieInput {
    char state[232];
    int skip;
    char repeat[24];
    int stickLimit;
};

static inline bool movieBusy(MpegSurface *surface) {
    return surface->m_mpeg ? surface->m_mpeg->sendCmd(4, 0) != 4 : false;
}

inline MovieControl::MovieControl(const void *movie) {
    initLoggerRender();
    void *heap = pdistd::memalign(64, 0x100000);
    allocShortmenuHeap(heap, 0x100000);
    registerControllers();
    setPageMode(2);
    g_mpegSurface.open(640, VideoHeight);
    playPageMovie(&g_mpegSurface, movie);
    setGameObject(&m_render);
    MovieInput *input = reinterpret_cast<MovieInput *>(this);
    input->stickLimit = 16;
    while (!input->skip) {
        ControlBase::onUpdate();
        if (!movieBusy(&g_mpegSurface))
            break;
    }
    m_render.startFade(VideoFrameRate / 2);
    do {
        ControlBase::onUpdate();
    } while (m_render.fading());
    g_mpegSurface.stopMovie();
    g_mpegSurface.close();
    setGameObject(0);
    setPageMode(2);
    freeShortmenuHeap();
    pdistd::free(heap);
    unregisterControllers();
}

// Plays one movie over its own small heap until it ends or a button skips it.
void playMenuMovie(const void *movie) {
    MovieControl control(movie);
}

} // namespace gt2k_menu

extern const VirtualSlot movieControlVtable[3] __asm__("_vt$Q29gt2k_menu12MovieControl");
extern const VirtualSlot movieControlVtable[3] = {
    VIRTUAL_SLOT(tf_MovieControl),
    VIRTUAL_SLOT(dtor_MovieControl),
    VIRTUAL_SLOT(onUpdate_ControlBase),
};

extern const VirtualSlot movieRenderVtable[5] __asm__("_vt$Q29gt2k_menu11MovieRender");
extern const VirtualSlot movieRenderVtable[5] = {
    VIRTUAL_SLOT(tf_MovieRender),
    VIRTUAL_SLOT(dtor_MovieRender),
    VIRTUAL_SLOT(update_MovieRender),
    VIRTUAL_SLOT(draw_MovieRender),
    VIRTUAL_SLOT(v04_GameObject),
};

__asm__(".comm __tiQ29gt2k_menu11MovieRender,12,8\n"
        ".comm __tiQ29gt2k_menu12MovieControl,12,8");

extern "C" {
extern int ti_MovieControl[3] __asm__("__tiQ29gt2k_menu12MovieControl");
void *tf_MovieControl() __asm__("__tfQ29gt2k_menu12MovieControl");
void *tf_MovieControl() {
    if (!ti_MovieControl[0]) {
        rtti_tf_ControlBase();
        __rtti_si(ti_MovieControl, "Q29gt2k_menu12MovieControl", rtti_ti_ControlBase);
    }
    return ti_MovieControl;
}

void dtor_MovieControl(void *object, int flags) __asm__("_$_Q29gt2k_menu12MovieControl");
void dtor_MovieControl(void *object, int flags) {
    unsigned char *base = static_cast<unsigned char *>(object);
    unsigned char *render = base + 0x28c;
// The Japanese movie image owns no buffer and has only its base destructor.
#if !GT3_DUAL_MPEG_RPC
    destroyItemBase(base + 0x2e8, 0);
#else
    destroyMpegImage(base + 0x2e8, 2);
#endif
    destroyRootObject(render + 4, 2);
    destroyGameObject(render, 2);
    destroyControlBase(base, flags);
}
}

namespace gt2k_menu {

static const float FADE_FRAMES = VideoFrameRate * 0.5f;
static const int FADE_RECT_HEIGHT = GT3_SELECT_EDITION(450, 448, 514);

void MovieRender::draw(Surface *context) {
    loadGtmodeRenderAssets(reinterpret_cast<const char *>(&g_mpegSurface));
    beginRender(context);
    reinterpret_cast<MpegImageOps *>(&m_image)->onDraw();
    if (m_fade >= 0) {
        float fade = m_fade;
        float one = 1.0f;
        pglEnable(6);
        pglAlphaFunc(68, one);
        pglColor4f(0.0f, 0.0f, 0.0f, one - fade / FADE_FRAMES);
        pglFillRect(0, 0, 642, FADE_RECT_HEIGHT);
    }
    endRender(context);
}

void MovieRender::update() {
    reinterpret_cast<MpegImageOps *>(&m_image)->onUpdate();
    if (m_fade > 0) {
        m_fade--;
    }
}

} // namespace gt2k_menu

extern "C" {
extern int ti_MovieRender[3] __asm__("__tiQ29gt2k_menu11MovieRender");
void *tf_MovieRender() __asm__("__tfQ29gt2k_menu11MovieRender");
void *tf_MovieRender() {
    if (!ti_MovieRender[0]) {
        rtti_tf_RenderBase();
        __rtti_si(ti_MovieRender, "Q29gt2k_menu11MovieRender", rtti_ti_RenderBase);
    }
    return ti_MovieRender;
}

void dtor_MovieRender(void *object, int flags) __asm__("_$_Q29gt2k_menu11MovieRender");
void dtor_MovieRender(void *object, int flags) {
    unsigned char *base = static_cast<unsigned char *>(object);
// The Japanese movie image owns no buffer and has only its base destructor.
#if !GT3_DUAL_MPEG_RPC
    destroyItemBase(base + 0x5c, 0);
#else
    destroyMpegImage(base + 0x5c, 2);
#endif
    destroyRootObject(base + 4, 2);
    destroyGameObject(base, flags);
}
}
