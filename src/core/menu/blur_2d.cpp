#include "core/graphics/pgl.h"
#include "core/graphics/surface.h"
#include "core/system/video_mode.h"
#include "core/system/virtual_slot.h"
#include "core/menu/operator_base.h"
#include "core/menu/operator_list.h"
#include "core/menu/menu_vtable_slots.h"

extern "C" void __Q29gt2k_menu10Transitive(void *);
extern "C" void __tfQ29gt2k_menu10Transitive(void);
extern "C" void _$_Q29gt2k_menu10Transitive(void *, int);
extern "C" void __dl__Q29gt2k_menu6ObjectPv(void *ptr);

extern "C" void setHudDrawMode(int mask);
extern "C" {
void slot_getBlur2DTypeInfo() __asm__("getBlur2DTypeInfo");
void slot_destroyBlur2D() __asm__("destroyBlur2D");
void slot_drawBlur2D() __asm__("drawBlur2D");
}

namespace gt2k_menu { extern Surface *g_loggerSurface; }
extern const VirtualSlot carModelShadowVtable[] __asm__("_vt$Q29gt2k_menu14CarModelShadow");
const VirtualSlot carModelShadowVtable[] __attribute__((aligned(8))) = {
    VIRTUAL_SLOT(getBlur2DTypeInfo),
    VIRTUAL_SLOT(destroyBlur2D),
    VIRTUAL_SLOT(onUpdate__Q29gt2k_menu10Transitive),
    VIRTUAL_SLOT(drawBlur2D),
    VIRTUAL_SLOT(onEvent__Q29gt2k_menu6Object),
    VIRTUAL_SLOT(onReserved__Q29gt2k_menu10Transitivei),
    VIRTUAL_SLOT(onTransitiveSlot6__Q29gt2k_menu10Transitive),
    VIRTUAL_SLOT(onStartHook__Q29gt2k_menu10Transitive),
    VIRTUAL_SLOT(onEndHook__Q29gt2k_menu10Transitive),
};
extern const char blur2DTypeName[] = "Q29gt2k_menu6Blur2D";
extern const float blur2DOffsets[][2];
__asm__(".comm __tiQ29gt2k_menu10Transitive,12,8");
__asm__(".comm blur2DTypeInfo,16,16");
extern int transitiveTypeInfo[4] __asm__("__tiQ29gt2k_menu10Transitive");
extern int blur2DTypeInfo[4];

struct BlurEffect {
    char base[28];
    const int *vtable;
    char pad[24];
    float scaleX;
    float scaleY;
};

extern "C" void drawBlur2D(BlurEffect *effect)
{
    if (effect->scaleX == 0.0f && effect->scaleY == 0.0f)
        return;

    Surface *surface = gt2k_menu::g_loggerSurface;
    Surface temp(*surface);
    temp.format = 0;
    temp.allocate();
    temp.bindDraw();
    surface->bindTexture();
    pglClearColor(0);
    setHudDrawMode(1);
    pglDisable(5);
    pglEnable(6);
    pglAlphaFunc(104, 0.125f);
    pglColor(0x80ffffffU);
    pglTexParameter(2, 0);
    pglTexParameter(3, 0);
    pglTexParameter(4, 2);
    pglTexParameter(5, 2);
    pglTexRegion(0, 0, surface->width - 1);
    pglTexRegion(1, 0, surface->getDisplayHeight() / 2 - 1);
    pglTexParameter(1, 0);
    pglField(0);

    for (int i = 0; i < 8; ++i) {
        float x = blur2DOffsets[i][0] * effect->scaleX;
        float y = blur2DOffsets[i][1] * effect->scaleY;
        pglTexRect(x, y,
                    x + temp.width, y + temp.getDisplayHeight(),
                    0.0f, 0.0f,
                    surface->width, surface->getDisplayHeight() - 0.5f);
    }

    temp.bindTexture();
    surface->bindDraw();
    pglDisable(6);
    pglField(1);
    pglTexRect(0.0f, 0.0f,
                surface->width, surface->getDisplayHeight() * 2.0f,
                0.0f, 0.0f,
                temp.width, temp.getDisplayHeight() - 0.5f);
    temp.release();
}

extern "C" void *constructBlur2D(BlurEffect *effect)
{
    __Q29gt2k_menu10Transitive(effect);
    effect->vtable = reinterpret_cast<const int *>(carModelShadowVtable);
    return effect;
}

extern "C" void *getBlur2DTypeInfo(void)
{
    if (!blur2DTypeInfo[0]) {
        __tfQ29gt2k_menu10Transitive();
        __rtti_si(blur2DTypeInfo, blur2DTypeName, transitiveTypeInfo);
    }
    return blur2DTypeInfo;
}

extern "C" void destroyBlur2D(void *object, int flags)
{
    _$_Q29gt2k_menu10Transitive(object, 0);
    if (flags & 1)
        __dl__Q29gt2k_menu6ObjectPv(object);
}

// Eight samples, one in each eighth of a pixel per axis, sized for 448 lines.
#define BLUR_OFFSET(x, y) { (x) * 56.0f / VideoHeight, (y) * 56.0f / VideoHeight }
static const float blur2DOffsetsData[][2] __asm__("blur2DOffsets") = {
    BLUR_OFFSET(-7, 7), BLUR_OFFSET(-5, -3), BLUR_OFFSET(-3, 3), BLUR_OFFSET(-1, -7),
    BLUR_OFFSET(1, -1), BLUR_OFFSET(3, 5), BLUR_OFFSET(5, -5), BLUR_OFFSET(7, 1),
};
__asm__(".globl blur2DOffsets");
