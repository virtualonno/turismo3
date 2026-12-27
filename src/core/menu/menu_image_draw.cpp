#include "gt3/compiler.h"
#include "core/system/heap_operations.h"
#include "loader/inflate.h"
#include "core/menu/anchored_quad.h"
#include "core/graphics/pgl.h"
#include "core/menu/menu_image.h"
#include "core/system/virtual_slot.h"
#include "core/menu/operator_base.h"
#include "core/menu/operator_list.h"
#include "core/menu/menu_vtable_slots.h"

void useStripTexture(PglTexture *texture);
void *currentMenuHeapAddress();
extern "C" void constructMenuTransitive(void *) __asm__("__Q29gt2k_menu10Transitive");
extern "C" void destroyMenuTransitive(void *, int) __asm__("_$_Q29gt2k_menu10Transitive");
extern "C" void __tfQ29gt2k_menu10Transitive(void);
extern "C" void deleteMenuObject(void *) __asm__("__dl__Q29gt2k_menu6ObjectPv");
extern "C" void packDrawableColors(void *, void *);
extern "C" void onDraw__Q29gt2k_menu8Drawable(void *);
void *relocateTexture(void *);
extern "C" void submitHudStrip(void *, void *, void *, void *, int);
extern "C" void setHudBlendAmount(int func, float reference);
extern "C" void pglPushMatrix();
extern "C" void pglPopMatrix();
extern "C" void *allocateHudVertices(int);
extern "C" void translateModel(float, float, float);
extern "C" void pglRotateZ(float);

struct TransitiveBase {
    char pad0[28];
    const void *vtable;
    char pad20[164];
    TransitiveBase() {
        constructMenuTransitive(this);
    }
    ~TransitiveBase() {
        destroyMenuTransitive(this, 0);
    }
};

struct RectBase : TransitiveBase {
    int borderStyle;
    float borderWidth;
    RectBase() : borderStyle(0), borderWidth(0.0f) {}
};

struct ImageBase : RectBase {
    TexTable *textures;
    int drawMode;
    int texIndex;
    ImageBase() : textures(0), drawMode(0), texIndex(0) {}
};

struct ImageGZCtor : ImageBase {
    ImageGZCtor(const void *data, unsigned int size) __asm__("constructMenuImageGz");
};

struct TextureHolder {
    unsigned char pad00[0xcc];
    TexTable *table;
    int drawMode;
    int index;

    int texWidth() const;
    int texHeight() const;
};

extern const VirtualSlot menuImageGzDispatch[9];
extern const VirtualSlot menuImageDispatch[9];
extern const char menuImageGzTypeName[];
extern const char menuImageTypeName[];
extern int menuRectTypeInfo[4];
__asm__(".comm __tiQ29gt2k_menu5Image,16,16");

extern int __tiQ29gt2k_menu5Image[4];
__asm__(".comm menuImageGzTypeInfo,16,16");

extern int menuImageGzTypeInfo[4];

extern "C" void drawRectangleBorder(MenuImage *rect);
extern "C" void drawMenuQuadOffsetSamples(MenuImage *drawable, void *colors, void *uv);
extern "C" void *__tfQ29gt2k_menu9Rectangle(void);
extern "C" float getMenuImageMaxU(MenuImage *image);
extern "C" float getMenuImageMaxV(MenuImage *image);
extern "C" void fillMenuImageQuadUv(MenuImage *image, float (*uv)[2], float u, float v);
extern "C" void fillMenuImageTiledUv(MenuImage *image, float (*uv)[2]);
extern "C" void syncMenuImageDimensions(MenuImage *image);
extern "C" void loadMenuImageGz(MenuImage *image, const void *data, unsigned int size);
extern "C" void *__tfQ29gt2k_menu5Image(void);

extern "C" float getMenuImageMaxU(MenuImage *image)
{
    unsigned long clamp = image->textures->entries[image->texIndex].clamp;
    int width = ((clamp >> 14) & 0x3ff) + 1;
    int size = 1;
    while (size <= 1024 && size < width)
        size <<= 1;
    return (float)width / (float)size;
}

extern "C" float getMenuImageMaxV(MenuImage *image)
{
    unsigned long clamp = image->textures->entries[image->texIndex].clamp;
    int height = ((clamp >> 34) & 0x3ff) + 1;
    int size = 1;
    while (size <= 1024 && size < height)
        size <<= 1;
    return (float)height / (float)size;
}

extern "C" void fillMenuImageQuadUv(MenuImage *image, float (*uv)[2], float u, float v)
{
    uv[0][0] = 0.0f;
    uv[0][1] = 0.0f;
    uv[1][1] = 0.0f;
    uv[2][0] = 0.0f;
    uv[1][0] = u;
    uv[2][1] = v;
    uv[3][0] = u;
    uv[3][1] = v;
}

extern "C" void fillMenuImageTiledUv(MenuImage *image, float (*uv)[2])
{
    uv[0][0] = 0.0f;
    uv[0][1] = 0.0f;
    uv[1][0] = image->scaleX;
    uv[1][1] = 0.0f;
    uv[2][0] = 0.0f;
    uv[2][1] = image->scaleY;
    uv[3][0] = image->scaleX;
    uv[3][1] = image->scaleY;
}

extern "C" void syncMenuImageDimensions(MenuImage *image)
{
    unsigned long clamp = image->textures->entries[image->texIndex].clamp;
    int width = ((clamp >> 14) & 0x3ff) + 1;
    int height = ((clamp >> 34) & 0x3ff) + 1;
    image->width = (float)width;
    image->height = (float)height;
}

extern "C" void onScaleHook__Q29gt2k_menu5Image(MenuImage *image)
{
    syncMenuImageDimensions(image);
}

extern "C" void drawMenuImage(MenuImage *image)
{
    if (!image->visible)
        return;
    if (!image->textures)
        return;
    gVramPool.uploadTexTable(image->textures);
    useStripTexture(&image->textures->entries[image->texIndex]);
    pglTexFlush();
    onDraw__Q29gt2k_menu8Drawable(image);
    void *colors = allocateHudVertices(1);
    packDrawableColors(image, colors);
    if (image->anchorX > 0.0f || image->anchorY > 0.0f) {
        float (*uv)[2] = (float (*)[2])allocateHudVertices(2);
        float maxU = getMenuImageMaxU(image);
        float maxV = getMenuImageMaxV(image);
        fillMenuImageQuadUv(image, uv, maxU, maxV);
        drawMenuQuadOffsetSamples(image, colors, uv);
    } else {
        switch (image->drawMode) {
        case 0: {
            void *verts = allocateHudVertices(3);
            float (*uv)[2] = (float (*)[2])allocateHudVertices(2);
            buildAnchoredQuad(image, verts, image->xAxis.cur, image->yAxis.cur, image->width, image->height);
            float maxU = getMenuImageMaxU(image);
            float maxV = getMenuImageMaxV(image);
            fillMenuImageQuadUv(image, uv, maxU, maxV);
            submitHudStrip(verts, 0, colors, uv, 4);
            break;
        }
        case 1: {
            void *verts = allocateHudVertices(3);
            float (*uv)[2] = (float (*)[2])allocateHudVertices(2);
            buildAnchoredQuad(image, verts, 0.0f, 0.0f, image->width, image->height);
            float maxU = getMenuImageMaxU(image);
            float maxV = getMenuImageMaxV(image);
            fillMenuImageQuadUv(image, uv, maxU, maxV);
            pglMatrixMode(0);
            pglPushMatrix();
            translateModel(image->xAxis.cur, image->yAxis.cur, 0.0f);
            pglRotateZ(image->scaleX);
            submitHudStrip(verts, 0, colors, uv, 4);
            pglPopMatrix();
            break;
        }
        case 2: {
            pglTexParameter(4, 0);
            pglTexParameter(5, 0);
            void *verts = allocateHudVertices(3);
            float (*uv)[2] = (float (*)[2])allocateHudVertices(2);
            buildAnchoredQuad(image, verts, image->xAxis.cur, image->yAxis.cur, image->width, image->height);
            fillMenuImageTiledUv(image, uv);
            submitHudStrip(verts, 0, colors, uv, 4);
            break;
        }
        }
    }
    drawRectangleBorder(image);
}

extern "C" void loadMenuImageGz(MenuImage *image, const void *data, unsigned int size)
{
    image->visible = 0;
    void *buf = pdistdAllocatorAllocate(currentMenuHeapAddress(), size, 16);
    image->textures = (TexTable *)buf;
    {
        GZIP::InflateBase inflater(static_cast<unsigned char *>(buf), static_cast<const unsigned char *>(data));
    }
    relocateTexture(image->textures);
    image->visible = 1;
}

ImageGZCtor::ImageGZCtor(const void *data, unsigned int size)
{
    vtable = menuImageGzDispatch;
    if (data)
        loadMenuImageGz((MenuImage *)this, data, size);
}

extern "C" void destroyMenuImageGz(MenuImage *image, int flags)
{
    image->vtable = menuImageGzDispatch;
    if (image->textures)
        pdistdAllocatorFree(currentMenuHeapAddress(), image->textures);
    image->textures = 0;
    destroyMenuTransitive(image, 0);
    if (flags & 1)
        deleteMenuObject(image);
}

extern "C" MenuImage *constructEmptyMenuImageGz(MenuImage *image)
{
    constructMenuTransitive(image);
    image->borderStyle = 0;
    image->vtable = menuImageGzDispatch;
    image->borderWidth = 0.0f;
    image->textures = 0;
    image->drawMode = 0;
    image->texIndex = 0;
    return image;
}

extern "C" void *menuImageGzTypeInfoFn(void)
{
    if (!menuImageGzTypeInfo[0]) {
        __tfQ29gt2k_menu5Image();
        __rtti_si(menuImageGzTypeInfo, menuImageGzTypeName, __tiQ29gt2k_menu5Image);
    }
    return menuImageGzTypeInfo;
}

void setWidgetTexCoordHeight(unsigned int param_0, unsigned int param_1) {
    *(unsigned int *)(unsigned char *)(param_0 + 212) = param_1;
    return;
}

void setWidgetTexCoordWidth(unsigned int param_0, unsigned int param_1) {
    *(unsigned int *)(unsigned char *)(param_0 + 208) = param_1;
    return;
}

void setWidgetColorIndex(unsigned int param_0, unsigned int param_1) {
    *(unsigned int *)(unsigned char *)(param_0 + 204) = param_1;
    return;
}

ee_u64 widgetColorIndex(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 204);
}

void setWidgetPaletteIndex(unsigned int param_0, unsigned int param_1) {
    *(unsigned int *)(unsigned char *)(param_0 + 204) = param_1;
    return;
}

extern "C" void flipMenuImageVertical(MenuImage *image)
{
    image->height = -image->height;
}

extern "C" void flipMenuImageHorizontal(MenuImage *image)
{
    image->width = -image->width;
}

extern "C" MenuImage *constructMenuImage(MenuImage *image, TexTable *textures)
{
    constructMenuTransitive(image);
    image->textures = textures;
    image->vtable = menuImageDispatch;
    image->borderStyle = 0;
    image->borderWidth = 0.0f;
    image->drawMode = 0;
    image->texIndex = 0;
    return image;
}

int TextureHolder::texWidth() const {
    unsigned long v = (table->entries[index].clamp >> 34) & 0x3ff;
    return v + 1;
}

int TextureHolder::texHeight() const {
    unsigned long v = (table->entries[index].clamp >> 14) & 0x3ff;
    return v + 1;
}

extern "C" void buildMenuImageUv(MenuImage *image, float (*uv)[2])
{
    float maxU = getMenuImageMaxU(image);
    float maxV = getMenuImageMaxV(image);
    fillMenuImageQuadUv(image, uv, maxU, maxV);
}

extern "C" void *__tfQ29gt2k_menu5Image(void)
{
    if (!__tiQ29gt2k_menu5Image[0]) {
        __tfQ29gt2k_menu9Rectangle();
        __rtti_si(__tiQ29gt2k_menu5Image, menuImageTypeName, menuRectTypeInfo);
    }
    return __tiQ29gt2k_menu5Image;
}

extern "C" void destroyMenuImage(void *object, int flags)
{
    destroyMenuTransitive(object, 0);
    if (flags & 1)
        deleteMenuObject(object);
}

extern "C" {
void slot_menuImageGzTypeInfoFn() __asm__("menuImageGzTypeInfoFn");
void slot_destroyMenuImageGz() __asm__("destroyMenuImageGz");
void slot_drawMenuImage() __asm__("drawMenuImage");
void slot___tfQ29gt2k_menu5Image() __asm__("__tfQ29gt2k_menu5Image");
void slot_destroyMenuImage() __asm__("destroyMenuImage");
}

extern const VirtualSlot menuImageGzDispatch[9] __attribute__((aligned(8))) = {
    { 0, 0, slot_menuImageGzTypeInfoFn },
    { 0, 0, slot_destroyMenuImageGz },
    { 0, 0, slot_onUpdate__Q29gt2k_menu10Transitive },
    { 0, 0, slot_drawMenuImage },
    { 0, 0, slot_onEvent__Q29gt2k_menu6Object },
    { 0, 0, slot_onReserved__Q29gt2k_menu10Transitivei },
    { 0, 0, slot_onScaleHook__Q29gt2k_menu5Image },
    { 0, 0, slot_onStartHook__Q29gt2k_menu10Transitive },
    { 0, 0, slot_onEndHook__Q29gt2k_menu10Transitive },
};

extern const VirtualSlot menuImageDispatch[9] __attribute__((aligned(8))) = {
    { 0, 0, slot___tfQ29gt2k_menu5Image },
    { 0, 0, slot_destroyMenuImage },
    { 0, 0, slot_onUpdate__Q29gt2k_menu10Transitive },
    { 0, 0, slot_drawMenuImage },
    { 0, 0, slot_onEvent__Q29gt2k_menu6Object },
    { 0, 0, slot_onReserved__Q29gt2k_menu10Transitivei },
    { 0, 0, slot_onScaleHook__Q29gt2k_menu5Image },
    { 0, 0, slot_onStartHook__Q29gt2k_menu10Transitive },
    { 0, 0, slot_onEndHook__Q29gt2k_menu10Transitive },
};

extern const char menuImageGzTypeName[] = "Q29gt2k_menu7ImageGZ";
extern const char menuImageTypeName[] = "Q29gt2k_menu5Image";
