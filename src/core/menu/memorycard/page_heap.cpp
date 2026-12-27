#include "core/graphics/pgl_matrix.h"
#include "ps2_hw.h"
#include "core/graphics/pgl_state.h"
#include "core/graphics/vram.h"
#include "core/menu/memorycard/icon_model.h"
#include "core/menu/page_curves.h"
#include "core/menu/page_manager.h"
#include "core/system/pdistd_allocator.h"
#include "gt3/compiler.h"
#include "core/race/r5900_math.h"
#include "core/graphics/pgl_packet.h"
#include "core/graphics/pgl_buffer.h"
#include "core/graphics/surface.h"
#include "core/hud/hud_texture.h"
#include "core/menu/memorycard/icon_colors.h"
#include <new>

pdistd::Allocator pageHeaps[2];
int pageHeapReady[2] = { 0, 0 };
int pageFlags[2] = { 0, 0 };
int *activePages[2] = { 0, 0 };

extern "C" unsigned shadeIconVertex(const IconLights *lights, const IconVector *normal, unsigned color);
void unpackIconTexture(short *out, const short *in, int size);

#define ALIGN16(value) (((value) + 15) & ~15)

// Reserves a block after the model and moves the cursor to the next 16-byte boundary.
static inline int takeBlock(int &cursor, int size) {
    int block = cursor;
    cursor = ALIGN16(block + ALIGN16(size));
    return block;
}

extern "C" int getPageDataSize(const void *data) {
    const int *p = reinterpret_cast<const int *>(data);
    int magic = *p++;
    if (magic != 0x10000) {
        return -1;
    }
    int version = *p++;
    if (version != 1 && version != 2 && version != 4 && version != 6 && version != 8) {
        return -1;
    }
    int flags = *p;
    p += 2;
    int count = *p++;
    if (count % 3 != 0 || count < 3) {
        return -1;
    }
    int groups = count / 3;
    if (groups > 600 && version == 1) {
        return -1;
    }
    if (groups > 550 && version == 2) {
        return -1;
    }
    if (groups > 500 && version == 4) {
        return -1;
    }
    if (groups > 450 && version == 6) {
        return -1;
    }
    if (groups > 400 && version == 8) {
        return -1;
    }
    p += (version * 2 + 4) * count;
    int size = 0x50;
    size += (count * version * 6 + 15) & ~15;
    size += (count * 4 + 15) & ~15;
    size += (count * 4 + 15) & ~15;
    int sectionCount = *p++;
    if (static_cast<unsigned int>(sectionCount) > 256) {
        return -1;
    }
    for (int i = 0; i < sectionCount; i++) {
        p += 3;
        int entryCount = *p++;
        if (static_cast<unsigned int>(entryCount) > 8) {
            return -1;
        }
        for (int j = 0; j < entryCount; j++) {
            p += 1;
            int itemCount = *p++;
            int byteSize = itemCount * 8;
            p = reinterpret_cast<const int *>(reinterpret_cast<const unsigned char *>(p) + byteSize);
            if (static_cast<unsigned int>(itemCount) > 10) {
                return -1;
            }
            if (i == 0) {
                size += 12;
                size += byteSize;
            }
        }
    }
    if (flags & 4) {
        if (flags & 8) {
            unsigned int extra = static_cast<unsigned int>(*p);
            if (extra > 0x10004) {
                return -1;
            }
        }
        size = (size + 15) & ~15;
        size += 0x8000;
    }
    return size;
}

// Unpacks a memory card icon into the page: one position set per shape, then texture
// coordinates, lit or opaque colors, the first animation's curves and the texture.
extern "C" IconModel *decodePageData(void *page, int size, const void *data, const IconLights *lights) {
    const int *in = (const int *)data;
    IconModel *model = new (page) IconModel;
    int next = (int)model + sizeof(IconModel);
    short *points = (short *)next;
    if (*in++ != 0x10000) return 0;
    model->shapeCount = *in++;
    model->positions = points;
    int stride = model->shapeCount * 6;
    int flags = *in;
    in += 2;
    model->shaded = (flags & 1) != 0;
    model->textured = (flags & 4) != 0;
    model->vertexCount = *in++;
    int count = model->vertexCount;
    takeBlock(next, count * stride);
    int uvs = takeBlock(next, count * 4);
    model->texCoords = (short *)uvs;
    short *texCoord = (short *)uvs;
    int rgbs = takeBlock(next, count * 4);
    model->colors = (unsigned *)rgbs;
    unsigned *color = (unsigned *)rgbs;
    int curves = next;
    short *position = points;
    const short *vertex = (const short *)in;
    int i;
    for (i = 0; i < model->vertexCount; ++i) {
        for (int j = 0; j < model->shapeCount; ++j) {
            int x, y, z;
            __asm__ volatile("lh %0,%1" : "=r"(x) : "m"(vertex[0]));
            __asm__ volatile("lh %0,%1" : "=r"(y) : "m"(vertex[1]));
            __asm__ volatile("lh %0,%1" : "=r"(z) : "m"(vertex[2]));
            // A shape record has a fourth halfword that the packed position array omits.
            position += 3;
            __asm__ volatile("sh %1,%0" : "=m"(position[-3]) : "r"(x));
            vertex += 4;
            __asm__ volatile("sh %1,%0" : "=m"(position[-2]) : "r"(y));
            __asm__ volatile("sh %1,%0" : "=m"(position[-1]) : "r"(z));
        }
        IconVector normal;
        int x, y, z;
        __asm__ volatile("lh %0,%1" : "=r"(x) : "m"(vertex[0]));
        __asm__ volatile("lh %0,%1" : "=r"(y) : "m"(vertex[1]));
        __asm__ volatile("lh %0,%1" : "=r"(z) : "m"(vertex[2]));
        const IconRawNormalVertex *tail = reinterpret_cast<const IconRawNormalVertex *>(vertex);
        int u = tail->u;
        int v = tail->v;
        unsigned rgb = tail->rgb;
        float fx, fy, fz;
        EE_MTC1_REG(fx, x);
        EE_MTC1_REG(fy, y);
        EE_MTC1_REG(fz, z);
        __asm__ volatile("cvt.s.w %0,%1" : "=f"(fx) : "f"(fx));
        __asm__ volatile("cvt.s.w %0,%1" : "=f"(fy) : "f"(fy));
        __asm__ volatile("cvt.s.w %0,%1" : "=f"(fz) : "f"(fz));
        vertex += 8;
        normal.x = fx * (1.0f / 4096.0f);
        normal.y = fy * (1.0f / 4096.0f);
        normal.z = fz * (1.0f / 4096.0f);
        texCoord[0] = u;
        texCoord[1] = v;
        texCoord += 2;
        if (lights) *color++ = shadeIconVertex(lights, &normal, rgb);
        else *color++ = (rgb & 0xffffff) | 0x80000000;
    }
    in = (const int *)vertex;
    IconAnimation *animation = &model->animation;
    int animationCount = *in++;
    animation->curves = (IconAnimation::Curve *)curves;
    animation->frameCount = *in++;
    animation->speed = *(const float *)in++;
    animation->offset = *in++;
    animation->count = *in++;
    next = curves + animation->count * sizeof(IconAnimation::Curve);
    for (i = 0; i < animation->count; ++i) {
        animation->curves[i].shape = *in++;
        animation->curves[i].keys = (IconCurveKey *)next;
        int keyCount = *in;
        const float *key = (const float *)(in + 1);
        animation->curves[i].count = keyCount;
        next += keyCount * sizeof(IconCurveKey);
        for (int j = 0; j < keyCount; ++j) {
            animation->curves[i].keys[j].frame = *key++;
            animation->curves[i].keys[j].value = *key++;
        }
        in = (const int *)key;
    }
    for (i = 1; i < animationCount; ++i) {
        in += 3;
        int curveCount = *in++;
        for (int j = 0; j < curveCount; ++j) {
            ++in;
            int keyCount = *in++;
            in += keyCount * 2;
        }
    }
    if (model->textured) {
        int block = ALIGN16(next);
        model->texture = (short *)block;
        if (flags & 8) {
            unpackIconTexture((short *)block, (const short *)(in + 1), *in);
        } else {
            short *out = (short *)block;
            const unsigned short *pixel = (const unsigned short *)in;
            for (i = 0; i < 128 * 128; ++i) *out++ = *pixel++ | 0x8000;
        }
    } else {
        model->texture = 0;
    }
    return model;
}

// Icon textures are run-length packed 16-bit pixels; the opaque bit is implied.
void unpackIconTexture(short *out, const short *in, int size) {
    const short *inEnd = (const short *)((const char *)in + (size & ~1));
    short *outEnd = (short *)((char *)out + 0x8000);
    while (in < inEnd && out < outEnd) {
        int run = *in++;
        if (run > 0) {
            short *pixels = out;
            short pixel = *in++ | 0x8000;
            for (int i = 0; i < run; ++i) {
                *pixels++ = pixel;
                if (pixels >= outEnd)
                    return;
            }
            out = pixels;
        } else if (run < 0) {
            short *pixels = out;
            run = -run;
            for (int i = 0; i < run; ++i) {
                *pixels++ = *in++ | 0x8000;
                if (pixels >= outEnd)
                    return;
                if (in >= inEnd)
                    return;
            }
            out = pixels;
        }
    }
}

extern "C" IconModel *allocateIconModel(int port, const void *data, const IconLights *lights, IconModelError *error) {
    // The original tests this variable before setting it; the port argument is never read.
    int heap = heap != 0;
    *error = ICON_MODEL_OK;
    if (!pageHeapReady[heap]) {
        *error = ICON_MODEL_NO_MEMORY;
        return 0;
    }
    int size = getPageDataSize(data);
    if (size < 0) {
        *error = ICON_MODEL_INVALID;
        return 0;
    }
    void *page = pageHeaps[heap].allocate(size, 16);
    if (!page) {
        *error = ICON_MODEL_NO_MEMORY;
        return 0;
    }
    IconModel *model = decodePageData(page, size, data, lights);
    if (!model) {
        *error = ICON_MODEL_INVALID;
        // Frees the failed result, not the page, so a bad icon leaks its allocation.
        pageHeaps[heap].free(model);
        return 0;
    }
    model->heap = heap;
    return model;
}

extern "C" void releaseMcIcon(void *icon, int skipSync) {
    IconModel *page = static_cast<IconModel *>(icon);
    if (page && --page->references < 0) {
        page->loaded = 0;
        if (!skipSync) setPageMode(2);
        pageHeaps[page->heap].free(page);
    }
}

extern "C" void clearCardIconModel(int index);

extern "C" int *loadCardIconModel(int index, const void *data, const IconLights *lights) {
    int *page = activePages[index];
    if (!page)
        return 0;
    clearCardIconModel(index);
    unsigned size = getPageDataSize(data);
    if (size > 0x25800)
        return 0;
    if (!decodePageData(page, size, data, lights))
        return 0;
    pageFlags[index] = 1;
    return page;
}

extern "C" void clearCardIconModel(int index)
{
    int *page = activePages[index];
    if (page) {
        if (pageFlags[index]) {
            page[1] = 0;
            setPageMode(2);
        }
        pageFlags[index] = 0;
    }
}

ee_u64 activeMemorycardPage(unsigned int param_0) {
    if (pageFlags[param_0])
        return (int)activePages[param_0];
    return 0;
}

void initializePageHeap(int index, void *memory, unsigned int size) {
    pageHeaps[index].reset();
    pageHeaps[index].init(memory, size);
    pageHeapReady[index] = 1;
}

extern "C" void releasePage(int index) {
    if (pageHeapReady[index]) {
        pageHeaps[index].release();
        pageHeaps[index].reset();
        pageHeapReady[index] = 0;
    }
}

void allocatePages() {
    if (!pageHeapReady[0] || !pageHeapReady[1]) return;
    for (int i = 0; i < 2; ++i) {
        activePages[i] = (int *)pageHeaps[i & 1].allocate(0x25800, 16);
        pageFlags[i] = 0;
    }
}

extern "C" void resetPages() {
    if (!pageHeapReady[0] || !pageHeapReady[1]) return;
    for (int i = 0; i < 2; ++i) {
        pageHeaps[i & 1].free(activePages[i]);
        activePages[i] = 0;
        pageFlags[i] = 0;
    }
}

IconLights::IconLights(const IconSourceVector *directions, const IconSourceVector *colors,
                       const IconSourceVector *ambientColor) {
    for (int i = 0; i < 3; ++i) {
        float x = directions[i].x;
        float scale = eeRsqrtf(1.0f, x * x + directions[i].y * directions[i].y +
                                         directions[i].z * directions[i].z);
        direction[i].x = x * scale;
        direction[i].y = directions[i].y * scale;
        direction[i].z = directions[i].z * scale;
        color[i].x = colors[i].x;
        color[i].y = colors[i].y;
        color[i].z = colors[i].z;
    }
    ambient.x = ambientColor->x;
    ambient.y = ambientColor->y;
    ambient.z = ambientColor->z;
}

extern "C" unsigned shadeIconVertex(const IconLights *lights, const IconVector *normal, unsigned color) {
    float r = lights->ambient.x, g = lights->ambient.y, b = lights->ambient.z;
    for (int i = 0; i < 3; ++i) {
        float dot = -(normal->x * lights->direction[i].x + normal->y * lights->direction[i].y + normal->z * lights->direction[i].z);
        if (dot > 0.0f) {
            r += dot * lights->color[i].x;
            g += dot * lights->color[i].y;
            b += dot * lights->color[i].z;
        }
    }
    r *= color & 0xff;
    g *= (color & 0xff00) >> 8;
    b *= (color & 0xff0000) >> 16;
    r = clamp(r, 0.0f, 255.0f);
    g = clamp(g, 0.0f, 255.0f);
    b = clamp(b, 0.0f, 255.0f);
    int blue = int(b) << 16;
    int green = int(g) << 8;
    unsigned red = 0x80000000 | int(r);
    return red | (blue | green);
}

extern "C" void pglTexRectf(float, float, float, float, float, float, float, float);
void renderIconMesh(IconModel *, float time);
// Constant, but the strip call takes writable pointers.
extern const float iconQuadUV[8] = {
    0.0f, 0.0f,
    1.0f, 0.0f,
    0.0f, 1.0f,
    1.0f, 1.0f,
};
extern const float iconQuadVertices[12] = {
    -1.0f, -1.0f, 0.0f,
    1.0f, -1.0f, 0.0f,
    -1.0f, 1.0f, 0.0f,
    1.0f, 1.0f, 0.0f,
};
extern const float iconBackdropVertices[12] = {
    -22.0f, -22.0f, -50.0f,
    22.0f * 1.5f, -22.0f, -50.0f,
    -22.0f, 22.0f * 1.2f, -50.0f,
    22.0f * 1.5f, 22.0f * 1.2f, -50.0f,
};

extern "C" void drawIconModel(IconModel *model, float x, float y, float width, float height,
                              float r, float g, float b, float a, float time) {
    if (!model->loaded) return;
    pglMatrixMode(1);
    pglPushMatrix();
    pglLoadIdentity();
    setCameraFrustum(-11.0f, 11.0f, -11.0f, 11.0f, 1.0f, 100.0f, 50.0f);
    pglMatrixMode(0);
    pglPushMatrix();
    pglLoadIdentity();
    pglPushAttrib(0x887);

    Surface color(0, 256, 256);
    Surface depth(color, 49);
    color.bindDraw();
    depth.bindDepth();
    pglClearColor(0);
    setHudDrawMode(3);
    pglEnable(17);
    submitHudStrip(const_cast<float *>(iconBackdropVertices), 0, model->background, 0, 4);
    translateModel(0.0f, -10.0f, -50.0f);
    gt2k_menu::setCameraParamFloat(-time * 30.0f);
    renderIconMesh(model, time);

    Surface icon(0, 128, 128);
    color.bindTexture();
    icon.bindDraw();
    pglTexParameter(3, 1);
    pglTexParameter(2, 1);
    pglDisable(5);
    pglDisable(6);
    pglColor4f(1.0f, 1.0f, 1.0f, 1.0f);
    pglTexRectf(0.0f, 0.0f, 128.0f, 128.0f, 0.5f, 0.5f, 256.5f, 256.5f);
    pglPopAttrib();
    pglMatrixMode(1);
    pglPopMatrix();
    pglMatrixMode(0);
    pglPopMatrix();

    pglPushMatrix();
    pglEnable(6);
    pglAlphaFunc(68, 1.0f);
    translateModel(x, y, 0.0f);
    scaleModel(width * 0.5f, height * 0.5f, 1.0f);
    pglColor4f(r * 2.0f, g * 2.0f, b * 2.0f, a * 2.0f);
    icon.bindTexture();
    submitHudStrip(const_cast<float *>(iconQuadVertices), 0, 0, const_cast<float *>(iconQuadUV), 4);
    pglPopMatrix();
}

extern "C" void drawModelTriangles(const void *vertices, const void *normals, const void *colors,
                                   const void *texCoords, int count);

// The shape blend is a hand-written multimedia sequence. Positions are packed points of three
// halfwords, and each 4.12 weight is loaded into a 128-bit register and spread over its lanes.
// The loads and stores around the arithmetic belong to the same sequence.
#define SPREAD_WEIGHT(w) EE_PCPYH_INPLACE(w)
#define LOAD_POINT(p, src) EE_LDL_LDR_MEM(p, *(const long *)(src))
// The products add up in HI and LO. The destination only receives the sums of x and z.
#define BLEND_FIRST(xz, p, w) EE_PMULTH(xz, p, w)
#define BLEND_NEXT(xz, p, w) EE_PMADDH(xz, p, w)
#define BLEND_LOW(xy) EE_PMFLO(xy)

float advanceIconAnimCycle(unsigned int animation, float time);

void renderIconMesh(IconModel *model, float time) {
    if (model->vertexCount <= 0) return;
    pglEnable(5);
    pglDisable(4);
    pglDisable(6);
    pglEnable(15);
    pglSetReadMode(0);
    pglPushMatrix();
    scaleModel(1.0f / 1024.0f, -1.0f / 1024.0f, -1.0f / 1024.0f);
    if (model->textured && model->texture) {
        pglEnable(2);
        gVramPool.uploadImage(2, 128, 128, model->texture);
        pglTexParameter(4, 2);
        pglTexParameter(5, 2);
        pglTexRegion(0, 0, 127);
        pglTexRegion(1, 0, 127);
        pglTexParameter(3, 1);
        pglTexParameter(2, 1);
        pglTexParameter(7, 0);
        pglTexEnv(0);
    } else {
        pglDisable(2);
    }
    int weights[8];
    model->animation.sampleWeights(time, weights);
    int left = model->vertexCount;
    short *vertices = (short *)allocateHudVertices((left * 8 + 15) >> 4);
    const short *in = model->positions;
    short *out = vertices;
    switch (model->shapeCount) {
    case 1:
        do {
            unsigned long a, b, c;
            LOAD_POINT(a, in);
            LOAD_POINT(b, in + 3);
            LOAD_POINT(c, in + 6);
            out += 12;
            __asm__ volatile("sd %1,%0" : "=m"(((unsigned long *)out)[-3]) : "r"(a));
            in += 9;
            __asm__ volatile("sd %1,%0" : "=m"(((unsigned long *)out)[-2]) : "r"(b));
            left -= 3;
            __asm__ volatile("sd %1,%0" : "=m"(((unsigned long *)out)[-1]) : "r"(c));
        } while (left);
        break;
    case 2: {
        u_long128 w0, w1;
        __asm__ volatile("lw %0,%1" : "=r"(w0) : "m"(weights[0]));
        __asm__ volatile("lw %0,%1" : "=r"(w1) : "m"(weights[1]));
        SPREAD_WEIGHT(w0);
        SPREAD_WEIGHT(w1);
        do {
            unsigned long xz, xy;
            unsigned long a, b;
            LOAD_POINT(a, in);
            LOAD_POINT(b, in + 3);
            BLEND_FIRST(xz, a, w0);
            BLEND_NEXT(xz, b, w1);
            out += 4;
            in += 6;
            BLEND_LOW(xy);
            xz >>= 12;
            __asm__ volatile("sh %1,%0" : "=m"(out[-4]) : "r"(xz));
            xy >>= 44;
            __asm__ volatile("sh %1,%0" : "=m"(out[-3]) : "r"(xy));
            xz >>= 32;
            __asm__ volatile("sh %1,%0" : "=m"(out[-2]) : "r"(xz));
        } while (--left);
        break;
    }
    case 4: {
        u_long128 w0, w1, w2, w3;
        __asm__ volatile("lw %0,%1" : "=r"(w0) : "m"(weights[0]));
        __asm__ volatile("lw %0,%1" : "=r"(w1) : "m"(weights[1]));
        __asm__ volatile("lw %0,%1" : "=r"(w2) : "m"(weights[2]));
        __asm__ volatile("lw %0,%1" : "=r"(w3) : "m"(weights[3]));
        SPREAD_WEIGHT(w0);
        SPREAD_WEIGHT(w1);
        SPREAD_WEIGHT(w2);
        SPREAD_WEIGHT(w3);
        do {
            unsigned long xz, xy;
            unsigned long a, b, c, d;
            LOAD_POINT(a, in);
            LOAD_POINT(b, in + 3);
            LOAD_POINT(c, in + 6);
            LOAD_POINT(d, in + 9);
            BLEND_FIRST(xz, a, w0);
            BLEND_NEXT(xz, b, w1);
            BLEND_NEXT(xz, c, w2);
            BLEND_NEXT(xz, d, w3);
            out += 4;
            in += 12;
            BLEND_LOW(xy);
            xz >>= 12;
            __asm__ volatile("sh %1,%0" : "=m"(out[-4]) : "r"(xz));
            xy >>= 44;
            __asm__ volatile("sh %1,%0" : "=m"(out[-3]) : "r"(xy));
            xz >>= 32;
            __asm__ volatile("sh %1,%0" : "=m"(out[-2]) : "r"(xz));
        } while (--left);
        break;
    }
    case 6: {
        u_long128 w0, w1, w2, w3, w4, w5;
        __asm__ volatile("lw %0,%1" : "=r"(w0) : "m"(weights[0]));
        __asm__ volatile("lw %0,%1" : "=r"(w1) : "m"(weights[1]));
        __asm__ volatile("lw %0,%1" : "=r"(w2) : "m"(weights[2]));
        __asm__ volatile("lw %0,%1" : "=r"(w3) : "m"(weights[3]));
        __asm__ volatile("lw %0,%1" : "=r"(w4) : "m"(weights[4]));
        __asm__ volatile("lw %0,%1" : "=r"(w5) : "m"(weights[5]));
        SPREAD_WEIGHT(w0);
        SPREAD_WEIGHT(w1);
        SPREAD_WEIGHT(w2);
        SPREAD_WEIGHT(w3);
        SPREAD_WEIGHT(w4);
        SPREAD_WEIGHT(w5);
        do {
            unsigned long xz, xy;
            unsigned long a, b, c, d, e, f;
            LOAD_POINT(a, in);
            LOAD_POINT(b, in + 3);
            LOAD_POINT(c, in + 6);
            LOAD_POINT(d, in + 9);
            LOAD_POINT(e, in + 12);
            LOAD_POINT(f, in + 15);
            BLEND_FIRST(xz, a, w0);
            BLEND_NEXT(xz, b, w1);
            BLEND_NEXT(xz, c, w2);
            BLEND_NEXT(xz, d, w3);
            BLEND_NEXT(xz, e, w4);
            BLEND_NEXT(xz, f, w5);
            out += 4;
            in += 18;
            BLEND_LOW(xy);
            xz >>= 12;
            __asm__ volatile("sh %1,%0" : "=m"(out[-4]) : "r"(xz));
            xy >>= 44;
            __asm__ volatile("sh %1,%0" : "=m"(out[-3]) : "r"(xy));
            xz >>= 32;
            __asm__ volatile("sh %1,%0" : "=m"(out[-2]) : "r"(xz));
        } while (--left);
        break;
    }
    case 8: {
        u_long128 w0, w1, w2, w3, w4, w5, w6, w7;
        __asm__ volatile("lw %0,%1" : "=r"(w0) : "m"(weights[0]));
        __asm__ volatile("lw %0,%1" : "=r"(w1) : "m"(weights[1]));
        __asm__ volatile("lw %0,%1" : "=r"(w2) : "m"(weights[2]));
        __asm__ volatile("lw %0,%1" : "=r"(w3) : "m"(weights[3]));
        __asm__ volatile("lw %0,%1" : "=r"(w4) : "m"(weights[4]));
        __asm__ volatile("lw %0,%1" : "=r"(w5) : "m"(weights[5]));
        __asm__ volatile("lw %0,%1" : "=r"(w6) : "m"(weights[6]));
        __asm__ volatile("lw %0,%1" : "=r"(w7) : "m"(weights[7]));
        // The original spreads the first weight three times; once is enough.
        SPREAD_WEIGHT(w0);
        SPREAD_WEIGHT(w0);
        SPREAD_WEIGHT(w0);
        SPREAD_WEIGHT(w1);
        SPREAD_WEIGHT(w2);
        SPREAD_WEIGHT(w3);
        SPREAD_WEIGHT(w4);
        SPREAD_WEIGHT(w5);
        SPREAD_WEIGHT(w6);
        SPREAD_WEIGHT(w7);
        do {
            unsigned long xz, xy;
            unsigned long a, b, c, d, e, f, g, h;
            LOAD_POINT(a, in);
            LOAD_POINT(b, in + 3);
            LOAD_POINT(c, in + 6);
            LOAD_POINT(d, in + 9);
            LOAD_POINT(e, in + 12);
            LOAD_POINT(f, in + 15);
            LOAD_POINT(g, in + 18);
            LOAD_POINT(h, in + 21);
            BLEND_FIRST(xz, a, w0);
            BLEND_NEXT(xz, b, w1);
            BLEND_NEXT(xz, c, w2);
            BLEND_NEXT(xz, d, w3);
            BLEND_NEXT(xz, e, w4);
            BLEND_NEXT(xz, f, w5);
            BLEND_NEXT(xz, g, w6);
            BLEND_NEXT(xz, h, w7);
            out += 4;
            in += 24;
            BLEND_LOW(xy);
            xz >>= 12;
            __asm__ volatile("sh %1,%0" : "=m"(out[-4]) : "r"(xz));
            xy >>= 44;
            __asm__ volatile("sh %1,%0" : "=m"(out[-3]) : "r"(xy));
            xz >>= 32;
            __asm__ volatile("sh %1,%0" : "=m"(out[-2]) : "r"(xz));
        } while (--left);
        break;
    }
    }
    // The strip renderer takes at most sixty vertices at a time.
    const short *texCoords = model->texCoords;
    left = model->vertexCount;
    unsigned *colors = model->colors;
    do {
        int batch = left > 60 ? 60 : left;
        left -= batch;
        drawModelTriangles(vertices, 0, colors, texCoords, batch / 3);
        texCoords += 120;
        colors += 60;
        vertices += 240;
    } while (left);
    pglPopMatrix();
    pglDisable(15);
}

namespace gt2k_menu {

static inline unsigned packColor(const IconColor *color, unsigned alpha) {
    return color->red | (color->green << 8) | (color->blue << 16) | (alpha << 24);
}

void setIconColors(unsigned *icon, const IconColor *a, const IconColor *b,
                   const IconColor *c, const IconColor *d, unsigned alpha) {
    icon[16] = packColor(a, alpha);
    icon[17] = packColor(b, alpha);
    icon[18] = packColor(c, alpha);
    icon[19] = packColor(d, alpha);
}

}

namespace gt2k_menu {

float PageCurves::sample(int index, float time) const {
    if (index >= count) return 1.0f;
    PageCurve *curve = curves + index;
    int size = curve->count;
    if (!size) return 1.0f;
    for (int i = 0; i < size; ++i) {
        CurveKey *next = curve->keys + i;
        if (time < next->time) {
            if (!i) return next->value;
            CurveKey *prev = curve->keys + (i - 1);
            float t = (time - prev->time) / (next->time - prev->time);
            return prev->value * (1.0f - t) + next->value * t;
        }
    }
    return curve->keys[size - 1].value;
}

} // namespace gt2k_menu

struct IconAnimCycle {
    unsigned int f_0;
    float f_4;
    float f_8;
};

float advanceIconAnimCycle(unsigned int param_0, float param_1) {
    struct IconAnimCycle *val_1;
    int val_2;
    float val_3, val_4;

    val_1 = (struct IconAnimCycle *)param_0;
    val_2 = val_1->f_0;
    val_3 = param_1 * val_1->f_4 * 60.0f;
    val_4 = val_3 + val_1->f_8;
    return val_4 - (float)(int)((unsigned int)(int)(val_4 / (float)val_2) * (unsigned int)val_2);
}

// Weights are 4.12 fixed point; an animation without positive weight shows the first shape.
void IconAnimation::sampleWeights(float time, int *weights) const {
    float values[8];
    int i;
    float frame = advanceIconAnimCycle((unsigned int)this, time);
    for (i = 0; i < 8; ++i) values[i] = 0.0f;
    float total = 0.0f;
    for (i = 0; i < count; ++i) {
        float value = ((const gt2k_menu::PageCurves *)this)->sample(i, frame);
        values[curves[i].shape] = value;
        total += value;
    }
    if (total <= 0.0f) {
        weights[0] = 4096;
        for (i = 1; i < 8; ++i) weights[i] = 0;
    } else {
        float scale = 4096.0f / total;
        for (i = 0; i < 8; ++i) weights[i] = (int)(values[i] * scale);
    }
}
