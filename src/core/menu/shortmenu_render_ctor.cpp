#include <new>
#include "core/system/unit_arena_64.h"
#include "core/race/race_camera_base.h"
#include "core/menu/shortmenu_render.h"
#include "core/menu/smart_index_double_range.h"
#include "core/menu/shortmenu_control_type.h"
#include "core/menu/shortmenu_page.h"

extern "C" {
void initRoot__Q29gt2k_menu10RenderBase();
void termRoot__Q29gt2k_menu10RenderBase();
}

namespace gt2k_menu {

extern int g_loggerRenderFlagA;
extern int g_loggerRenderFlagB;

struct ShortmenuRenderFlags {
    unsigned char pad0[0x5c];
    int enabled;

    void enable();
};

struct RenderCallback {
    virtual void pad0();
    virtual void onStep();
};

ShortmenuRender::ShortmenuRender()
    : RenderBase(), m_renderPaused(1), m_target(0) {
}

void ShortmenuRenderOps::init() {
    initRoot__Q29gt2k_menu10RenderBase();
}

void ShortmenuRenderOps::step() {
    termRoot__Q29gt2k_menu10RenderBase();
}

void ShortmenuRender::update() {
    RenderCallback *cb = reinterpret_cast<RenderCallback *>(m_target);
    if (cb != 0 && m_renderPaused != 0) {
        cb->onStep();
    }
    m_root.RootObject::onUpdate();
}

void ShortmenuRender::draw(RenderContext *context) {
    g_loggerRenderFlagA = 0;
    g_loggerRenderFlagB = 0;
    if (m_target) {
        m_target->drawTarget(context);
    }
    RenderBase::draw(context);
}

} // namespace gt2k_menu

struct EntryPair88 {
    unsigned char base[88];
    unsigned int field88;
    unsigned int field92;
};

void setShortmenuRenderTarget(unsigned int param_0, unsigned int param_1) {
    ((EntryPair88 *)param_0)->field88 = param_1;
    return;
}

void clearShortmenuRenderTarget(unsigned int param_0) {
    ((EntryPair88 *)param_0)->field88 = 0;
    return;
}

void clearShortmenuRenderPaused(unsigned int param_0) {
    ((EntryPair88 *)param_0)->field92 = 0;
    return;
}

namespace gt2k_menu {

void ShortmenuRenderFlags::enable() {
    enabled = 1;
}

} // namespace gt2k_menu
