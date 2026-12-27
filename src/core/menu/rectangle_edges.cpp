#include "core/hud/hud_texture.h"
#include "core/menu/anchored_quad.h"
#include "core/menu/menu_image.h"
#include "core/menu/transitive_offsets.h"
#include "core/system/virtual_slot.h"
#include "core/menu/operator_base.h"
#include "core/menu/operator_list.h"
#include "core/menu/menu_vtable_slots.h"

extern "C" void constructMenuTransitive(void *) __asm__("__Q29gt2k_menu10Transitive");
extern "C" void destroyMenuTransitive(void *, int) __asm__("_$_Q29gt2k_menu10Transitive");
extern "C" void callTransitiveTypeInfo(void) __asm__("__tfQ29gt2k_menu10Transitive");
extern "C" void deleteMenuObject(void *) __asm__("__dl__Q29gt2k_menu6ObjectPv");
extern "C" void drawMenuQuadOffsetSamples(MenuImage *drawable, void *colors, void *uv);
extern "C" void packDrawableColors(void *, void *);
extern "C" void onDraw__Q29gt2k_menu8Drawable(void *);

extern int transitiveTypeInfo[3] __asm__("__tiQ29gt2k_menu10Transitive");
extern int menuRectTypeInfo[4];
__asm__(".comm menuRectTypeInfo,12,8\n"
        ".globl _GLOBAL_$F$menuRectTypeInfo\n"
        "_GLOBAL_$F$menuRectTypeInfo = _GLOBAL_$F$anchorRectangleEdges__9gt2k_menuPQ29gt2k_menu9Rectanglei\n");
extern const VirtualSlot rectangleVtable[9] __asm__("_vt$Q29gt2k_menu9Rectangle");
extern const char menuRectTypeName[];

extern "C" void drawRectangleBorder(MenuImage *rect);

static inline void setVert(float (*v)[3], int idx, float x, float y, float z)
{
    v[idx][0] = x;
    v[idx][1] = y;
    v[idx][2] = z;
}

namespace gt2k_menu {

// Moves a centred rectangle so that the edges named in the mask land on its
// position: 1 left, 2 right, 4 top, 8 bottom.
void anchorRectangleEdges(Rectangle *rect, int edges) {
    int side = edges & 3;
    switch (side) {
    case 1:
        rect->m_posX.translate(rect->m_scaleX * 0.5f);
        break;
    case 2:
        rect->m_posX.translateBack(rect->m_scaleX * 0.5f);
        break;
    }
    side = edges & 12;
    switch (side) {
    case 4:
        rect->m_posY.translate(rect->m_scaleY * 0.5f);
        break;
    case 8:
        rect->m_posY.translateBack(rect->m_scaleY * 0.5f);
        break;
    }
}

} // namespace gt2k_menu

extern "C" void drawRectangleLeftEdge(MenuImage *rect, unsigned int color)
{
    float cx, cy;
    reinterpret_cast<const gt2k_menu::TransitiveWave4 *>(rect)->getGlobalOffset(&cx, &cy);
    float (*verts)[3] = (float (*)[3])allocateHudVertices(3);
    setVert(verts, 0, cx - rect->width * 0.5f, cy - rect->height * 0.5f, 0.0f);
    setVert(verts, 1, cx - rect->width * 0.5f + rect->borderWidth, cy - rect->height * 0.5f + rect->borderWidth, 0.0f);
    setVert(verts, 2, cx - rect->width * 0.5f, cy + rect->height * 0.5f, 0.0f);
    setVert(verts, 3, cx - rect->width * 0.5f + rect->borderWidth, cy + rect->height * 0.5f - rect->borderWidth, 0.0f);
    pglColor(color);
    submitHudStrip(verts[0], 0, 0, 0, 4);
}

extern "C" void drawRectangleRightEdge(MenuImage *rect, unsigned int color)
{
    float cx, cy;
    reinterpret_cast<const gt2k_menu::TransitiveWave4 *>(rect)->getGlobalOffset(&cx, &cy);
    float (*verts)[3] = (float (*)[3])allocateHudVertices(3);
    setVert(verts, 0, cx + rect->width * 0.5f, cy - rect->height * 0.5f, 0.0f);
    setVert(verts, 1, cx + rect->width * 0.5f - rect->borderWidth, cy - rect->height * 0.5f + rect->borderWidth, 0.0f);
    setVert(verts, 2, cx + rect->width * 0.5f, cy + rect->height * 0.5f, 0.0f);
    setVert(verts, 3, cx + rect->width * 0.5f - rect->borderWidth, cy + rect->height * 0.5f - rect->borderWidth, 0.0f);
    pglColor(color);
    submitHudStrip(verts[0], 0, 0, 0, 4);
}

extern "C" void drawRectangleTopEdge(MenuImage *rect, unsigned int color)
{
    float cx, cy;
    reinterpret_cast<const gt2k_menu::TransitiveWave4 *>(rect)->getGlobalOffset(&cx, &cy);
    float (*verts)[3] = (float (*)[3])allocateHudVertices(3);
    setVert(verts, 0, cx + rect->width * 0.5f, cy - rect->height * 0.5f, 0.0f);
    setVert(verts, 1, cx + rect->width * 0.5f - rect->borderWidth, cy - rect->height * 0.5f + rect->borderWidth, 0.0f);
    setVert(verts, 2, cx - rect->width * 0.5f, cy - rect->height * 0.5f, 0.0f);
    setVert(verts, 3, cx - rect->width * 0.5f + rect->borderWidth, cy - rect->height * 0.5f + rect->borderWidth, 0.0f);
    pglColor(color);
    submitHudStrip(verts[0], 0, 0, 0, 4);
}

extern "C" void drawRectangleBottomEdge(MenuImage *rect, unsigned int color)
{
    float cx, cy;
    reinterpret_cast<const gt2k_menu::TransitiveWave4 *>(rect)->getGlobalOffset(&cx, &cy);
    float (*verts)[3] = (float (*)[3])allocateHudVertices(3);
    setVert(verts, 0, cx + rect->width * 0.5f, cy + rect->height * 0.5f, 0.0f);
    setVert(verts, 1, cx + rect->width * 0.5f - rect->borderWidth, cy + rect->height * 0.5f - rect->borderWidth, 0.0f);
    setVert(verts, 2, cx - rect->width * 0.5f, cy + rect->height * 0.5f, 0.0f);
    setVert(verts, 3, cx - rect->width * 0.5f + rect->borderWidth, cy + rect->height * 0.5f - rect->borderWidth, 0.0f);
    pglColor(color);
    submitHudStrip(verts[0], 0, 0, 0, 4);
}

extern "C" void drawRectangleBorderStyle1(MenuImage *rect)
{
    pglEnable(6);
    pglAlphaFunc(66, 1.0f);
    drawRectangleLeftEdge(rect, 0x80808080U);
    drawRectangleTopEdge(rect, 0x80808080U);
    pglAlphaFunc(72, 1.0f);
    drawRectangleRightEdge(rect, 0x80808080U);
    drawRectangleBottomEdge(rect, 0x80808080U);
    pglAlphaFunc(68, 1.0f);
}

extern "C" void drawRectangleBorderStyle2(MenuImage *rect)
{
    pglEnable(6);
    pglAlphaFunc(72, 1.0f);
    drawRectangleLeftEdge(rect, 0x80808080U);
    drawRectangleTopEdge(rect, 0x80808080U);
    pglAlphaFunc(66, 1.0f);
    drawRectangleRightEdge(rect, 0x80808080U);
    drawRectangleBottomEdge(rect, 0x80808080U);
    pglAlphaFunc(68, 1.0f);
}

extern "C" void drawRectangleShadow(MenuImage *rect)
{
    float cx, cy;
    pglEnable(6);
    pglAlphaFunc(66, 1.0f);
    reinterpret_cast<const gt2k_menu::TransitiveWave4 *>(rect)->getGlobalOffset(&cx, &cy);
    float (*verts)[3] = (float (*)[3])allocateHudVertices(6);
    setVert(verts, 0, cx - rect->width * 0.5f, cy + rect->height * 0.5f, 0.0f);
    setVert(verts, 1, cx - rect->width * 0.5f + rect->borderWidth, cy + rect->height * 0.5f, 0.0f);
    setVert(verts, 2, cx - rect->width * 0.5f, cy + rect->height * 0.5f + rect->borderWidth, 0.0f);
    setVert(verts, 3, cx + rect->width * 0.5f, cy + rect->height * 0.5f, 0.0f);
    setVert(verts, 4, cx + rect->width * 0.5f + rect->borderWidth, cy + rect->height * 0.5f + rect->borderWidth, 0.0f);
    setVert(verts, 5, cx + rect->width * 0.5f, cy - rect->height * 0.5f + rect->borderWidth, 0.0f);
    setVert(verts, 6, cx + rect->width * 0.5f + rect->borderWidth, cy - rect->height * 0.5f, 0.0f);
    setVert(verts, 7, cx + rect->width * 0.5f, cy - rect->height * 0.5f, 0.0f);
    unsigned int *colors = (unsigned int *)allocateHudVertices(2);
    unsigned int c = ((unsigned int)(rect->alpha * 128.0f) << 24) | 0x00808080U;
    colors[0] = 0;
    colors[2] = 0;
    colors[4] = 0;
    colors[6] = 0;
    colors[7] = 0;
    colors[1] = c;
    colors[3] = c;
    colors[5] = c;
    submitHudStrip(verts[0], 0, colors, 0, 8);
}

extern "C" void onDraw__Q29gt2k_menu9Rectangle(MenuImage *rect)
{
    if (!rect->visible)
        return;
    onDraw__Q29gt2k_menu8Drawable(rect);
    void *colors = allocateHudVertices(1);
    packDrawableColors(rect, colors);
    if (rect->anchorX > 0.0f || rect->anchorY > 0.0f) {
        drawMenuQuadOffsetSamples(rect, colors, 0);
    } else {
        void *verts = allocateHudVertices(3);
        buildAnchoredQuad(rect, verts, rect->xAxis.cur, rect->yAxis.cur, rect->width, rect->height);
        submitHudStrip(static_cast<float *>(verts), 0, static_cast<unsigned int *>(colors), 0, 4);
    }
    drawRectangleBorder(rect);
}

extern "C" void drawRectangleBorder(MenuImage *rect)
{
    switch (rect->borderStyle) {
    case 0:
        break;
    case 1:
        drawRectangleBorderStyle1(rect);
        break;
    case 2:
        drawRectangleBorderStyle2(rect);
        break;
    case 3:
        drawRectangleShadow(rect);
        break;
    }
}

extern "C" void setRectangleBorder(MenuImage *rect, int style, float width)
{
    rect->borderStyle = style;
    rect->borderWidth = width;
}

extern "C" MenuImage *constructMenuRectangle(MenuImage *rect)
{
    constructMenuTransitive(rect);
    rect->borderStyle = 0;
    rect->vtable = rectangleVtable;
    rect->borderWidth = 0.0f;
    return rect;
}

extern "C" void *rtti_tf_Rectangle(void) __asm__("__tfQ29gt2k_menu9Rectangle");
extern "C" void *rtti_tf_Rectangle(void)
{
    if (!menuRectTypeInfo[0]) {
        callTransitiveTypeInfo();
        __rtti_si(menuRectTypeInfo, menuRectTypeName, transitiveTypeInfo);
    }
    return menuRectTypeInfo;
}

extern "C" void destroyMenuRectangle(void *object, int flags)
{
    destroyMenuTransitive(object, 0);
    if (flags & 1)
        deleteMenuObject(object);
}

extern "C" {
void slot___tfQ29gt2k_menu9Rectangle() __asm__("__tfQ29gt2k_menu9Rectangle");
void slot_destroyMenuRectangle() __asm__("destroyMenuRectangle");
void slot_onDraw__Q29gt2k_menu9Rectangle() __asm__("onDraw__Q29gt2k_menu9Rectangle");
}

extern const VirtualSlot rectangleVtable[9] __asm__("_vt$Q29gt2k_menu9Rectangle");
const VirtualSlot rectangleVtable[9] __attribute__((aligned(8))) = {
    VIRTUAL_SLOT(__tfQ29gt2k_menu9Rectangle),
    VIRTUAL_SLOT(destroyMenuRectangle),
    VIRTUAL_SLOT(onUpdate__Q29gt2k_menu10Transitive),
    VIRTUAL_SLOT(onDraw__Q29gt2k_menu9Rectangle),
    VIRTUAL_SLOT(onEvent__Q29gt2k_menu6Object),
    VIRTUAL_SLOT(onReserved__Q29gt2k_menu10Transitivei),
    VIRTUAL_SLOT(onTransitiveSlot6__Q29gt2k_menu10Transitive),
    VIRTUAL_SLOT(onStartHook__Q29gt2k_menu10Transitive),
    VIRTUAL_SLOT(onEndHook__Q29gt2k_menu10Transitive),
};

extern const char menuRectTypeName[] = "Q29gt2k_menu9Rectangle";
