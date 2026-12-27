#include "core/menu/operator_base.h"
#include "core/menu/operator_list.h"
#include "core/menu/button_list_types.h"
#include "core/menu/smart_index_double_range.h"
#include "core/menu/render_base.h"
#include "core/menu/shortmenu_page.h"
#include "core/system/virtual_slot.h"
#include "core/menu/menu_vtable_slots.h"

class MpegSurface;
void loadGtmodeRenderAssets(const char *path);

extern "C" {
void __Q29gt2k_menu10RenderBase(void *self);
void destroyRootObject(void *object, int flags) __asm__("_$_Q29gt2k_menu10RootObject");
void destroyGameObject(void *object, int flags) __asm__("_$_10GameObject");
void *rtti_tf_RenderBase() __asm__("__tfQ29gt2k_menu10RenderBase");
extern int rtti_ti_RenderBase[3] __asm__("__tiQ29gt2k_menu10RenderBase");
void slot_tf_GtmodeRender() __asm__("__tfQ29gt2k_menu12GtmodeRender");
void slot_destroyGtmodeRender() __asm__("destroyGtmodeRender__9gt2k_menuPvi");
void slot_flushGtmodeRender() __asm__("flush__Q29gt2k_menu15GtmodeRenderOps");
void slot_bindGtmodeRender() __asm__("bind__Q29gt2k_menu15GtmodeRenderOpsi");
}

extern const VirtualSlot gtmodeRenderVtable[5] __asm__("_vt$Q29gt2k_menu12GtmodeRender");

namespace gt2k_menu {

extern MpegSurface g_mpegSurface;

struct GtmodeRenderBase {
    const void *vtable;
    unsigned char pad04[0x54];
    GtmodeRenderBase() { __Q29gt2k_menu10RenderBase(this); }
};

class GtmodeRenderCtor : public GtmodeRenderBase {
public:
    GtmodeRenderCtor();
};

GtmodeRenderCtor::GtmodeRenderCtor() : GtmodeRenderBase() {
    vtable = gtmodeRenderVtable;
}

void GtmodeRenderOps::init() {
    reinterpret_cast<RenderBase *>(this)->initRoot();
}

void GtmodeRenderOps::step() {
    reinterpret_cast<RenderBase *>(this)->termRoot();
}

void GtmodeRenderOps::flush() {
    reinterpret_cast<RenderBase *>(this)->RenderBase::update();
}

void GtmodeRenderOps::bind(int arg) {
    loadGtmodeRenderAssets(reinterpret_cast<const char *>(&g_mpegSurface));
    reinterpret_cast<RenderBase *>(this)->RenderBase::draw(reinterpret_cast<RenderContext *>(arg));
}

} // namespace gt2k_menu

extern const VirtualSlot gtmodeRenderVtable[5] = {
    VIRTUAL_SLOT(tf_GtmodeRender),
    VIRTUAL_SLOT(destroyGtmodeRender),
    VIRTUAL_SLOT(flushGtmodeRender),
    VIRTUAL_SLOT(bindGtmodeRender),
    VIRTUAL_SLOT(v04_GameObject),
};

__asm__(".comm __tiQ29gt2k_menu12GtmodeRender,12,8");

extern "C" {
extern int ti_GtmodeRender[3] __asm__("__tiQ29gt2k_menu12GtmodeRender");
void *tf_GtmodeRender() __asm__("__tfQ29gt2k_menu12GtmodeRender");
void *tf_GtmodeRender() {
    if (!ti_GtmodeRender[0]) {
        rtti_tf_RenderBase();
        __rtti_si(ti_GtmodeRender, "Q29gt2k_menu12GtmodeRender", rtti_ti_RenderBase);
    }
    return ti_GtmodeRender;
}
}

namespace gt2k_menu {

void destroyGtmodeRender(void *object, int flags) {
    unsigned char *base = reinterpret_cast<unsigned char *>(object);
    destroyRootObject(base + 4, 2);
    destroyGameObject(base, flags);
}

} // namespace gt2k_menu
