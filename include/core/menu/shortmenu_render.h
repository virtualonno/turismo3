#ifndef GT3_CORE_MENU_SHORTMENU_RENDER_H
#define GT3_CORE_MENU_SHORTMENU_RENDER_H

#include "core/menu/object.h"
#include "core/menu/render_base.h"
#include "core/system/virtual_slot.h"

namespace gt2k_menu {

class ShortmenuRenderTarget {
public:
    const VirtualSlot *vtable;
    void drawTarget(RenderContext *context) {
        const VirtualSlot &slot = vtable[45];
        reinterpret_cast<void (*)(void *, RenderContext *)>(slot.function)(
            reinterpret_cast<char *>(this) + slot.adjust, context);
    }
};

class ShortmenuRender : public RenderBase {
public:
    ShortmenuRenderTarget *m_target;
    int m_renderPaused;

    ShortmenuRender() __asm__("__Q29gt2k_menu19ShortmenuRenderInit");
    virtual void update() __asm__("updateShortmenuRenderRoot__9gt2k_menuPv");
    virtual void draw(RenderContext *context);
};

} // namespace gt2k_menu

#endif
