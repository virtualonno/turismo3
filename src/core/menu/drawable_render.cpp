#include "gt3/compiler.h"
#include "core/graphics/pgl.h"
#include "core/graphics/surface.h"
#include "core/menu/anchored_quad.h"
#include "core/menu/menu_color.h"
#include "core/menu/menu_image.h"
#include "core/menu/menu_spring.h"
#include "core/menu/object.h"
#include "core/menu/transitive_offsets.h"
#include "core/system/video_mode.h"
#include "core/system/virtual_slot.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#include "core/menu/menu_vtable_slots.h"

static inline float clampRange(float value, float lo, float hi)
{
    if (value < lo)
        value = lo;
    if (value > hi)
        value = hi;
    return value;
}

struct Color4f {
    float r;
    float g;
    float b;
    float a;
    void operator=(const Color4f &other) {
        r = other.r;
        g = other.g;
        b = other.b;
        a = other.a;
    }
    void addA(float delta) { a = clampRange(a + delta, 0.0f, 1.0f); }
    void addB(float delta) { b = clampRange(b + delta, 0.0f, 1.0f); }
    void addG(float delta) { g = clampRange(g + delta, 0.0f, 1.0f); }
    void addR(float delta) { r = clampRange(r + delta, 0.0f, 1.0f); }
};

struct CoordAxis {
    int mode;
    int param;
    float value;
    void set(float val) {
        mode = 0;
        value = val;
        param = 0;
    }
    void add(float delta) {
        value += delta;
    }
};

struct Drawable {
    Drawable *prev;
    Drawable *next;
    Drawable *first;
    Drawable *last;
    Drawable *parent;
    int state;
    float priority;
    const void *vtable;
    CoordAxis x;
    CoordAxis y;
    float width;
    float height;
    Color4f colors[4];
    float anchorX;
    float anchorY;
    void (*customDraw)(Drawable *);
    float scaleX;
    float scaleY;
    float offsetX;
    float offsetY;
    Drawable *anchor;
    int anchorFlags;
    float alpha;
    int renderFlags;
    int visible;
};

struct AnchoredColor {
    float r, g, b, a;
};

struct AnchoredSpring {
    float velocity;
    float target;
    float value;
};

struct AnchoredItemView {
    unsigned char object[32];
    AnchoredSpring posX;
    AnchoredSpring posY;
    float width;
    float height;
    AnchoredColor colors[4];
    float anchorX;
    float anchorY;
    unsigned int customDraw;
    float scaleX;
    float scaleY;
    float offsetX;
    float offsetY;
    unsigned int flags;
    unsigned int anchorFlags;
    float depth;
    unsigned int renderFlags;
    unsigned int blendMode;
};

struct TransitiveInitListStorage {
    void *head, *tail;
    const int *dispatch;
};

struct TransitiveStorage {
    int object[7];
    const void *dispatch;
    gt2k_menu::MenuSpring x, y;
    float scaleX, scaleY;
    gt2k_menu::MenuColor colors[4];
    int uv[2], customDraw, characterLimit, rect[3], anchor, anchorAxes;
    float alpha;
    int flag, visible;
    TransitiveInitListStorage children;
    int ordered, active;
};

extern "C" {
void constructMenuObject(TransitiveStorage *object) __asm__("__Q29gt2k_menu6Object");
void destroyMenuObjectBase(void *, int) __asm__("_$_Q29gt2k_menu6Object");
void deleteMenuObject(void *) __asm__("__dl__Q29gt2k_menu6ObjectPv");
void *drawableObjectTypeFn(void) __asm__("__tfQ29gt2k_menu6Object");
unsigned int pack__CQ29gt2k_menu9MenuColorf(const Color4f *, float);
void *allocateHudVertices(int);
void submitHudStrip(void *, void *, void *, void *, int);
void setHudBlend(int func);
void setHudBlendAmount(int func, float reference);
}

namespace gt2k_menu {
extern Surface *g_loggerSurface;

#define TV_KIND(p)   (*reinterpret_cast<const int *>(reinterpret_cast<const unsigned char *>(p) + 0x14))

struct QuadTint {
    unsigned char base[sizeof(Drawable)];
    MenuSpring x, y;
    float width, height;
    MenuColor colors[4];

    void setColor(unsigned rgba);
    void setColors(unsigned a, unsigned b, unsigned c, unsigned d);
    void setColor(unsigned rgba, unsigned i);
    void setColor(unsigned i, float r, float g, float b, float a);
    void assign(unsigned rgba, unsigned i);
};

static inline void setChannel(float &channel, float value) {
    channel = value;
}

inline void QuadTint::assign(unsigned rgba, unsigned i) {
    MenuColor color(rgba);
    colors[i].copyFrom(&color);
}
} // namespace gt2k_menu

static const float menuAxisScale[2] = { 1000.0f, 0.0f };
extern const float imageSampleOffsets[16][2];
extern const VirtualSlot menuDrawableDispatch[6] __asm__("_vt$Q29gt2k_menu8Drawable");
extern const char drawableTypeName[];
extern int menuObjectTypeInfo[2] __asm__("__tiQ29gt2k_menu6Object");
__asm__(".comm __tiQ29gt2k_menu8Drawable,16,16");

extern int __tiQ29gt2k_menu8Drawable[4];

extern "C" float getGlobalX__CQ29gt2k_menu10Transitive(Drawable *drawable);
extern "C" float getGlobalY__CQ29gt2k_menu10Transitive(Drawable *drawable);
extern "C" void resetDrawableRenderState(void);

extern "C" void drawMenuQuadOffsetSamples(MenuImage *drawable, void *colors, void *uv)
{
    pglAlphaFunc(100, drawable->scaleX);
    pglEnable(4);
    setHudBlendAmount(6, 0.0f);
    for (int i = 0; i < 16; ++i) {
        float (*verts)[3] = (float (*)[3])allocateHudVertices(3);
        float dx = imageSampleOffsets[i][0];
        float dy = imageSampleOffsets[i][1];
        verts[0][0] = drawable->xAxis.get() - drawable->width * 0.5f + dx * drawable->anchorX;
        verts[0][1] = drawable->yAxis.get() - drawable->height * 0.5f + dy * drawable->anchorY;
        verts[0][2] = 0.0f;
        verts[1][0] = drawable->xAxis.get() + drawable->width * 0.5f + dx * drawable->anchorX;
        verts[1][1] = drawable->yAxis.get() - drawable->height * 0.5f + dy * drawable->anchorY;
        verts[1][2] = 0.0f;
        verts[2][0] = drawable->xAxis.get() - drawable->width * 0.5f + dx * drawable->anchorX;
        verts[2][1] = drawable->yAxis.get() + drawable->height * 0.5f + dy * drawable->anchorY;
        verts[2][2] = 0.0f;
        verts[3][0] = drawable->xAxis.get() + drawable->width * 0.5f + dx * drawable->anchorX;
        verts[3][1] = drawable->yAxis.get() + drawable->height * 0.5f + dy * drawable->anchorY;
        verts[3][2] = 0.0f;
        submitHudStrip(verts, 0, colors, uv, 4);
    }
}

extern "C" void buildAnchoredQuad(const void *item, void *output, float x, float y, float w, float h)
{
    const gt2k_menu::Transitive *drawable = static_cast<const gt2k_menu::Transitive *>(item);
    float (*vertices)[3] = static_cast<float (*)[3]>(output);
    float ox = 0.0f;
    float oy = 0.0f;
    gt2k_menu::Transitive *anchor = drawable->m_anchor;
    if (anchor && anchor->objectState() != 3) {
        switch (drawable->m_anchorAxes & 3) {
        case 1:
            ox = anchor->getGlobalX();
            break;
        case 2:
            oy = anchor->getGlobalY();
            break;
        case 3:
            static_cast<const gt2k_menu::TransitiveWave4 *>(anchor)->getAccumPos(&ox, &oy);
            break;
        }
    }
    float hw = w * 0.5f;
    float hh = h * 0.5f;
    float x0 = x - hw + ox;
    float y0 = y - hh + oy;
    float x1 = x + hw + ox + 0.5f;
    float y1 = y + hh + oy + 0.5f;
    vertices[0][0] = x0;
    vertices[0][1] = y0;
    vertices[0][2] = 0.0f;
    vertices[1][0] = x1;
    vertices[1][1] = y0;
    vertices[1][2] = 0.0f;
    vertices[2][0] = x0;
    vertices[2][1] = y1;
    vertices[2][2] = 0.0f;
    vertices[3][0] = x1;
    vertices[3][1] = y1;
    vertices[3][2] = 0.0f;
}

namespace gt2k_menu {

void buildItemQuadVerts(void *item, float *verts, float x, float y, float w, float h) {
    buildAnchoredQuad(item, verts, x, y, w, h);
    verts[7] *= 448.0f / VideoHeight;
    verts[10] *= 448.0f / VideoHeight;
}

} // namespace gt2k_menu

extern "C" void packDrawableColors(Drawable *drawable, unsigned int *outColors)
{
    for (int i = 0; i < 4; ++i) {
        outColors[i] = pack__CQ29gt2k_menu9MenuColorf(&drawable->colors[i], drawable->alpha);
    }
}

namespace gt2k_menu {

void TransitiveWave4::getGlobalOffset(float *outX, float *outY) const {
    float gx = 0.0f;
    float gy = 0.0f;
    if (m_anchor && TV_KIND(m_anchor) != 3) {
        if (m_anchorAxes & 1) {
            gx = m_anchor->getGlobalX();
        }
        if (m_anchorAxes & 2) {
            gy = m_anchor->getGlobalY();
        }
    }
    *outX = m_posX.position + gx;
    *outY = m_posY.position + gy;
}

} // namespace gt2k_menu

extern "C" float getGlobalX__CQ29gt2k_menu10Transitive(Drawable *drawable)
{
    if (drawable->anchor)
        return getGlobalX__CQ29gt2k_menu10Transitive(drawable->anchor) + drawable->x.value;
    return drawable->x.value;
}

extern "C" float getGlobalY__CQ29gt2k_menu10Transitive(Drawable *drawable)
{
    if (drawable->anchor)
        return getGlobalY__CQ29gt2k_menu10Transitive(drawable->anchor) + drawable->y.value;
    return drawable->y.value;
}

namespace gt2k_menu {

void TransitiveWave4::getAccumPos(float *outX, float *outY) const {
    *outX = *outY = 0.0f;
    if (m_anchor) {
        static_cast<TransitiveWave4 *>(m_anchor)->getAccumPos(outX, outY);
    }
    *outX += m_posX.position;
    *outY += m_posY.position;
}

} // namespace gt2k_menu

extern "C" void resetDrawableRenderState(void)
{
    pglDisable(4);
    setHudBlendAmount(6, 1.0f);
    pglEnable(6);
    pglAlphaFunc(68, 1.0f);
    pglDisable(5);
    setHudBlend(3);
    pglBlendFunc(1, 1, 1, 1);
    pglTexParameter(0, 1);
    pglTexParameter(1, 0);
    pglTexParameter(2, 1);
    pglTexParameter(3, 1);
}

extern "C" void onDraw__Q29gt2k_menu8Drawable(Drawable *drawable)
{
    if (drawable->customDraw) {
        drawable->customDraw(drawable);
        return;
    }
    if (drawable->renderFlags & 1) {
        if (drawable->renderFlags & 2) {
            pglTexParameter(2, 1);
            pglTexParameter(3, 1);
        } else {
            pglTexParameter(2, 0);
            pglTexParameter(3, 0);
        }
        pglEnable(6);
        switch (drawable->renderFlags & 0xf0) {
        case 0x00:
            pglDisable(4);
            pglAlphaFunc(68, 1.0f);
            break;
        case 0x10:
            pglDisable(4);
            pglAlphaFunc(72, 1.0f);
            break;
        case 0x20:
            pglDisable(4);
            pglAlphaFunc(66, 1.0f);
            break;
        case 0x30:
            pglEnable(4);
            setHudBlendAmount(5, 0.5f);
            pglAlphaFunc(132, 1.0f);
            break;
        }
    } else {
        resetDrawableRenderState();
    }
}

float anchoredItemDepth(unsigned int param_0) {
    return reinterpret_cast<AnchoredItemView *>(param_0)->depth;
}

ee_u64 anchoredItemFlags(unsigned int param_0) {
    return (int)reinterpret_cast<AnchoredItemView *>(param_0)->flags;
}

float anchoredItemOffsetY(unsigned int param_0) {
    return reinterpret_cast<AnchoredItemView *>(param_0)->offsetY;
}

float anchoredItemOffsetX(unsigned int param_0) {
    return reinterpret_cast<AnchoredItemView *>(param_0)->offsetX;
}

float anchoredItemScaleY(unsigned int param_0) {
    return reinterpret_cast<AnchoredItemView *>(param_0)->scaleY;
}

float anchoredItemScaleX(unsigned int param_0) {
    return reinterpret_cast<AnchoredItemView *>(param_0)->scaleX;
}

float anchoredItemAnchorY(unsigned int param_0) {
    return reinterpret_cast<AnchoredItemView *>(param_0)->anchorY;
}

float anchoredItemAnchorX(unsigned int param_0) {
    return reinterpret_cast<AnchoredItemView *>(param_0)->anchorX;
}

extern "C" Color4f *drawableColorAt(Drawable *drawable, int index)
{
    return &drawable->colors[index];
}

float anchoredItemCornerAlpha(unsigned int param_0, unsigned int param_1) {
    return reinterpret_cast<AnchoredItemView *>((param_1 << 4) + param_0)->colors[0].a;
}

float anchoredItemCornerBlue(unsigned int param_0, unsigned int param_1) {
    return reinterpret_cast<AnchoredItemView *>((param_1 << 4) + param_0)->colors[0].b;
}

float anchoredItemCornerGreen(unsigned int param_0, unsigned int param_1) {
    return reinterpret_cast<AnchoredItemView *>((param_1 << 4) + param_0)->colors[0].g;
}

float anchoredItemCornerRed(unsigned int param_0, unsigned int param_1) {
    return reinterpret_cast<AnchoredItemView *>((param_1 << 4) + param_0)->colors[0].r;
}

float anchoredItemHeight(unsigned int param_0) {
    return reinterpret_cast<AnchoredItemView *>(param_0)->height;
}

float anchoredItemWidth(unsigned int param_0) {
    return reinterpret_cast<AnchoredItemView *>(param_0)->width;
}

float anchoredItemPosY(unsigned int param_0) {
    return reinterpret_cast<AnchoredItemView *>(param_0)->posY.value;
}

float anchoredItemPosX(unsigned int param_0) {
    return reinterpret_cast<AnchoredItemView *>(param_0)->posX.value;
}

float *offsetFloatArray11(float *p) { return p + 11; }

float *offsetFloatArray8(float *p) { return p + 8; }

extern "C" void addDrawableAlpha(Drawable *drawable, float delta)
{
    drawable->alpha = clampRange(drawable->alpha + delta, 0.0f, 1.0f);
}

void addFloatSlot38(float *values, float delta) { values[38] += delta; }

void addFloatSlot37(float *values, float delta) { values[37] += delta; }

extern "C" void addDrawableF90(Drawable *drawable, float delta)
{
    drawable->scaleY += delta;
}

extern "C" void addDrawableF8c(Drawable *drawable, float delta)
{
    drawable->scaleX += delta;
}

extern "C" void setDrawableF80FromF84(Drawable *drawable, float delta)
{
    drawable->anchorX = clampRange(drawable->anchorY + delta, 0.0f, 1.0f);
}

extern "C" void addDrawableF80(Drawable *drawable, float delta)
{
    drawable->anchorX = clampRange(drawable->anchorX + delta, 0.0f, 1.0f);
}

extern "C" void addDrawableColorA(Drawable *drawable, unsigned int index, float delta)
{
    drawable->colors[index].addA(delta);
}

extern "C" void addDrawableColorB(Drawable *drawable, unsigned int index, float delta)
{
    drawable->colors[index].addB(delta);
}

extern "C" void addDrawableColorG(Drawable *drawable, unsigned int index, float delta)
{
    drawable->colors[index].addG(delta);
}

extern "C" void addDrawableColorR(Drawable *drawable, unsigned int index, float delta)
{
    drawable->colors[index].addR(delta);
}

extern "C" void addDrawableHeight(Drawable *drawable, float delta)
{
    drawable->height += delta;
}

extern "C" void addDrawableWidth(Drawable *drawable, float delta)
{
    drawable->width += delta;
}

extern "C" void addDrawableY(Drawable *drawable, float delta)
{
    drawable->y.add(delta);
}

extern "C" void addDrawableX(Drawable *drawable, float delta)
{
    drawable->x.add(delta);
}

extern "C" void setDrawableRenderFlags(Drawable *drawable, int mask)
{
    drawable->renderFlags |= 1;
    drawable->renderFlags |= mask;
}

void setAnchoredItemBlendMode(unsigned int param_0, unsigned int param_1) {
    reinterpret_cast<AnchoredItemView *>(param_0)->blendMode = param_1;
}

void setAnchoredItemDepth(unsigned int param_0, float param_1) {
    reinterpret_cast<AnchoredItemView *>(param_0)->depth = param_1;
}

extern "C" void setDrawableAnchor(Drawable *drawable, Drawable *anchor, int flags)
{
    drawable->anchor = anchor;
    drawable->anchorFlags = flags;
}

extern "C" void setDrawableAuxRect(Drawable *drawable, float val0, float val1, float val2, float val3)
{
    drawable->scaleX = val0;
    drawable->scaleY = val1;
    drawable->offsetX = val2;
    drawable->offsetY = val3;
}

void setFloatField152(unsigned int param_0, float param_1) {
    reinterpret_cast<AnchoredItemView *>(param_0)->offsetY = param_1;
}

void setFloatField148(unsigned int param_0, float param_1) {
    reinterpret_cast<AnchoredItemView *>(param_0)->offsetX = param_1;
}

void setAnchoredItemScaleY(unsigned int param_0, float param_1) {
    reinterpret_cast<AnchoredItemView *>(param_0)->scaleY = param_1;
}

void setFloatField140(unsigned int param_0, float param_1) {
    reinterpret_cast<AnchoredItemView *>(param_0)->scaleX = param_1;
}

void setWordField136(unsigned int param_0, unsigned int param_1) {
    reinterpret_cast<AnchoredItemView *>(param_0)->customDraw = param_1;
}

void setFloatField132(unsigned int param_0, float param_1) {
    reinterpret_cast<AnchoredItemView *>(param_0)->anchorY = param_1;
}

void setFloatField128(unsigned int param_0, float param_1) {
    reinterpret_cast<AnchoredItemView *>(param_0)->anchorX = param_1;
}

namespace gt2k_menu {

void QuadTint::setColor(unsigned rgba) {
    assign(rgba, 0);
    assign(rgba, 1);
    assign(rgba, 2);
    assign(rgba, 3);
}

} // namespace gt2k_menu

extern "C" void setDrawableColor(Drawable *drawable, const Color4f *color, int index)
{
    drawable->colors[index] = *color;
}

namespace gt2k_menu {

void QuadTint::setColors(unsigned a, unsigned b, unsigned c, unsigned d) {
    assign(a, 0);
    assign(b, 1);
    assign(c, 2);
    assign(d, 3);
}

void QuadTint::setColor(unsigned rgba, unsigned i) {
    MenuColor color(rgba);
    setChannel(colors[i].r, color.r);
    setChannel(colors[i].g, color.g);
    setChannel(colors[i].b, color.b);
    setChannel(colors[i].a, color.a);
}

void QuadTint::setColor(unsigned i, float r, float g, float b, float a) {
    setChannel(colors[i].r, r);
    setChannel(colors[i].g, g);
    setChannel(colors[i].b, b);
    setChannel(colors[i].a, a);
}

} // namespace gt2k_menu

void setAnchoredItemCornerAlpha(unsigned int param_0, unsigned int param_1, float param_2) {
    reinterpret_cast<AnchoredItemView *>((param_1 << 4) + param_0)->colors[0].a = param_2;
}

void setAnchoredItemCornerBlue(unsigned int param_0, unsigned int param_1, float param_2) {
    reinterpret_cast<AnchoredItemView *>((param_1 << 4) + param_0)->colors[0].b = param_2;
}

void setAnchoredItemCornerGreen(unsigned int param_0, unsigned int param_1, float param_2) {
    reinterpret_cast<AnchoredItemView *>((param_1 << 4) + param_0)->colors[0].g = param_2;
}

void setAnchoredItemCornerRed(unsigned int param_0, unsigned int param_1, float param_2) {
    reinterpret_cast<AnchoredItemView *>((param_1 << 4) + param_0)->colors[0].r = param_2;
}

unsigned int setAnchoredItemBounds(unsigned int address, float first, float second, float third, float fourth) {
    AnchoredItemView *item = reinterpret_cast<AnchoredItemView *>(address);
    float *start = &item->posX.velocity;
    float *end = &item->posY.velocity;
    start[0] = 0.0f;
    start[1] = 0.0f;
    start[2] = first;
    end[0] = 0.0f;
    end[1] = 0.0f;
    end[2] = second;
    item->width = third;
    item->height = fourth;
    return reinterpret_cast<unsigned int>(start);
}

void setAnchoredItemHeight(unsigned int param_0, float param_1) {
    reinterpret_cast<AnchoredItemView *>(param_0)->height = param_1;
}

void setFloatField56(unsigned int param_0, float param_1) {
    reinterpret_cast<AnchoredItemView *>(param_0)->width = param_1;
}

extern "C" void setDrawableY(Drawable *drawable, float y)
{
    drawable->y.set(y);
}

extern "C" void setDrawableX(Drawable *drawable, float x)
{
    drawable->x.set(x);
}

static inline void constructDrawable(TransitiveStorage *item) {
    constructMenuObject(item);
    item->dispatch = menuDrawableDispatch;
    item->x.setPosition(0.0f);
    item->y.setPosition(0.0f);
    item->scaleY = item->scaleX = 100.0f;
    gt2k_menu::MenuColor *color = item->colors;
    for (int left = 3; left != -1; --left) {
        color->r = 0.502f;
        color->g = 0.502f;
        color->b = 0.502f;
        color->a = 0.502f;
        ++color;
    }
}

TransitiveStorage *initializeDrawable(TransitiveStorage *item) {
    constructDrawable(item);
    item->uv[0] = 0;
    item->uv[1] = 0;
    item->customDraw = 0;
    item->characterLimit = 0;
    item->rect[0] = 0;
    item->rect[1] = 0;
    item->rect[2] = 0;
    item->anchor = 0;
    item->alpha = 1.0f;
    item->flag = 0;
    item->visible = 1;
    return item;
}

extern "C" void setDrawableVertex(Drawable *drawable, float (*vertices)[3], int index, float x, float y)
{
    vertices[index][0] = x;
    vertices[index][1] = y;
    vertices[index][2] = 0.0f;
}

extern "C" float drawableScreenHeight(Drawable *drawable)
{
    float h = drawable->height;
    return h * ((float)gt2k_menu::g_loggerSurface->getDisplayHeight() / 448.0f);
}

extern "C" float drawableScreenWidth(Drawable *drawable)
{
    return drawable->width * ((float)gt2k_menu::g_loggerSurface->width / 640.0f);
}

extern "C" float drawableScreenY(Drawable *drawable)
{
    float y = drawable->y.value;
    return (y - 0.0f) * ((float)gt2k_menu::g_loggerSurface->getDisplayHeight() / 448.0f);
}

extern "C" float drawableScreenX(Drawable *drawable)
{
    return (drawable->x.value - 0.0f) * ((float)gt2k_menu::g_loggerSurface->width / 640.0f);
}

extern "C" unsigned int packDrawableColorAt(Drawable *drawable, int index)
{
    return pack__CQ29gt2k_menu9MenuColorf(&drawable->colors[index], drawable->alpha);
}

extern "C" void buildDrawableQuad(Drawable *drawable, float (*vertices)[3])
{
    gt2k_menu::buildItemQuadVerts(drawable, reinterpret_cast<float *>(vertices), drawable->x.value, drawable->y.value, drawable->width, drawable->height);
}

extern "C" void buildDrawableQuadAt(Drawable *drawable, float (*vertices)[3], float x, float y)
{
    gt2k_menu::buildItemQuadVerts(drawable, reinterpret_cast<float *>(vertices), x, y, drawable->width, drawable->height);
}

extern "C" void buildDrawableAnchoredQuad(Drawable *drawable, float (*vertices)[3])
{
    buildAnchoredQuad(drawable, vertices, drawable->x.value, drawable->y.value, drawable->width, drawable->height);
}

extern "C" void buildDrawableAnchoredQuadAt(Drawable *drawable, float (*vertices)[3], float x, float y)
{
    buildAnchoredQuad(drawable, vertices, x, y, drawable->width, drawable->height);
}

extern "C" float menuAxisScaleAt(int index)
{
    return menuAxisScale[index];
}

extern "C" void *drawableTypeFn(void) __asm__("__tfQ29gt2k_menu8Drawable");
extern "C" void *drawableTypeFn(void)
{
    if (!__tiQ29gt2k_menu8Drawable[0]) {
        drawableObjectTypeFn();
        __rtti_si(__tiQ29gt2k_menu8Drawable, drawableTypeName, menuObjectTypeInfo);
    }
    return __tiQ29gt2k_menu8Drawable;
}

// Drawable adds nothing that has to be released.
extern "C" void destroyDrawable(void *object, int flags) __asm__("_$_Q29gt2k_menu8Drawable");

extern "C" void destroyDrawable(void *object, int flags)
{
    destroyMenuObjectBase(object, 0);
    if (flags & 1)
        deleteMenuObject(object);
}

extern const float imageSampleOffsets[16][2] __attribute__((aligned(8))) = {
    { -1.5f, -1.75f },
    { -1.5f, -0.75f },
    { -1.5f, 0.25f },
    { -1.5f, 1.25f },
    { -0.5f, -1.25f },
    { -0.5f, -0.25f },
    { -0.5f, 0.75f },
    { -0.5f, 1.75f },
    { 0.5f, -1.75f },
    { 0.5f, -0.75f },
    { 0.5f, 0.25f },
    { 0.5f, 1.25f },
    { 1.5f, -1.25f },
    { 1.5f, -0.25f },
    { 1.5f, 0.75f },
    { 1.5f, 1.75f },
};

extern "C" {
void slot___tfQ29gt2k_menu8Drawable() __asm__("__tfQ29gt2k_menu8Drawable");
void slot__$_Q29gt2k_menu8Drawable() __asm__("_$_Q29gt2k_menu8Drawable");
}

// Drawable's virtual table: it adds a destructor and drawing to Object.
__asm__(".rdata\n"
        ".align 3\n"
        ".globl _vt$Q29gt2k_menu14ButtonListBase\n"
        "_vt$Q29gt2k_menu14ButtonListBase:\n");
const VirtualSlot menuDrawableDispatch[6] = {
    { 0, 0, slot___tfQ29gt2k_menu8Drawable },
    { 0, 0, slot__$_Q29gt2k_menu8Drawable },
    { 0, 0, slot_menuObjectOnUpdate },
    { 0, 0, slot_onDraw__Q29gt2k_menu8Drawable },
    { 0, 0, slot_onEvent__Q29gt2k_menu6Object },
    { 0, 0, slot_onReserved__Q29gt2k_menu6Objecti },
};

extern const char drawableTypeName[] = "Q29gt2k_menu8Drawable";
