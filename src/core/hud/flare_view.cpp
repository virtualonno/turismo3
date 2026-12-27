#include "ps2_hw.h"
#include "core/graphics/car_light.h"
#include "core/graphics/ee_math.h"
#include "core/graphics/flare.h"
#include "core/graphics/model_resource.h"
#include "core/graphics/pgl.h"
#include "core/graphics/pgl_matrix.h"
#include "core/graphics/scene_light.h"
#include "core/graphics/surface.h"
#include "core/graphics/vram.h"
#include "core/hud/flare_element.h"
#include "core/system/database_io.h"
#include "core/system/pdi_math.h"
#include "core/system/pdistd_heap.h"
#include "core/system/video_mode.h"
#include "core/system/virtual_slot.h"
#include "core/system/rtti_runtime.h"

extern "C" {
float *allocateHudVertices(int count);
void appendModelStrip(float *vertices, void *normals, void *colors, void *texCoords, int count,
                      const unsigned char *lengths);
void readDisplayStrip(ReadbackStrip *strip, void *pixels);
void pglPushMatrix();
void pglPopMatrix();
void pglLoadIdentity();
void beginHudStrips();
void endHudStrips();
void slot___tf10FlareClass() __asm__("__tf10FlareClass");
void slot_destroyFlare__FP10FlareClassi() __asm__("destroyFlare__FP10FlareClassi");
}

void useStripTexture(PglTexture *texture);
void finishFlareProjection(FlareClass *flare, const SceneVector *position, float r, float g,
                           float b, float alpha, float radius);
int projectFlarePoint(FlareClass *flare, const SceneVector *point, float intensity, float size);
int projectFlareSource(FlareSource *source, SceneVector *position, float intensity, float size);

// The EE passes aspect in f12, independently of the integer argument slots.
void setupFlareStrip(ReadbackStrip *, float, int, int, int, int, int, int, int, int, int, int)
    __asm__("initializeStrip__FP13ReadbackStripiiiiiiiiiif");
// The caller passes a layer parameter in f13, overwritten by the point test.
bool testFlareSample(FlareClass *, const SceneVector *, float, float)
    __asm__("testFlarePoint__FP10FlareClassPC11SceneVectorf");
extern int raceStartupFlags[];

// Texture coordinates of the corners of one strip.
static inline const char *flareGlareImage() { return "race/glare.img"; }
static inline const char *flareBinFile() { return "race/flare.bin"; }
static inline const char *flareReflectionImage() { return "race/reflection.img"; }

extern const float flareStripCoordinates[4][2] __attribute__((aligned(16))) = {
    { 0.0f, 0.0f }, { 1.0f, 0.0f }, { 0.0f, 1.0f }, { 1.0f, 1.0f },
};

struct FlareDispatchData {
    VirtualSlot slots[2];
    char className[16];
    char allocName[16];
};

extern __attribute__((aligned(16))) const FlareDispatchData flareDispatch = {
    {
        VIRTUAL_SLOT(__tf10FlareClass),
        VIRTUAL_SLOT(destroyFlare__FP10FlareClassi),
    },
    "10FlareClass",
    "bad_alloc",
};

__asm__(".comm __ti10FlareClass,8,8");
extern int flareClassTypeInfoObj[2] __asm__("__ti10FlareClass");

struct FlareView {
    ReadbackStrip strip;
    void *resources[4];
    Surface samples, target;
    unsigned char storage[2560 - 252];
    int sampleCount;
    SceneVector sourcePosition;
    float sourceRadius, sourceColor[3];
    int visible, mode, skipTest, lightCount;
    unsigned char lights[6208 - 2608];
    int elementCount;
    unsigned char elements[2400];
    float verticalScale;
    float projection[16];
    FlareLayer lampLayer;
    FlareLayer layers[8];
};

struct FlareReadback {
    int base, height, position;
    char stripState[128];
    Surface source, target;
    void *pixels;
    char samples[2304];
    int sampleCount;
    char glareState[40];
    int glareCount;
    char flareState[3600];
    int flareCount;
};

struct FlareProfile {
    unsigned char reserved[8680];
    float settings[12];
};

struct VisibleFlare {
    SceneVector eye;
    float facing;
    int visible;
    const FlareElement *source;
};

struct CarFlare {
    SceneVector eye;
    const CarLightEntry *source;
    int visible;
    float intensity;
    float stretchX, stretchY;
    float depth;
};

struct FlareResources {
    ReadbackStrip strip;
    void *glare;
    ModelPacket *model;
    void *auxiliary;
    void *reflection;

    FlareResources(const VirtualSlot *&table) {
        glare = 0;
        model = 0;
        auxiliary = 0;
        reflection = 0;
        table = flareDispatch.slots;
    }
};

struct FlareStorage : FlareResources {
    Surface samples, target;
    int *aligned;
    unsigned char storage[2592 - 256];
    int visible, mode;
    unsigned char state[8736 - 2600];
    FlareLayer layers[8];
    float parameters[7];
    const VirtualSlot *dispatch;
    FlareStorage();
};

struct MeterStripSource {
    unsigned char data[136];
    TexTable *textures;
};

// A FlareView up to its mode.
struct FlareState {
    unsigned char view[2596];
    int mode;
};

// A SceneVector is three packed words; vf16 carries them through VU0.
#define LOAD_VECTOR(v) do { \
    const PackedVector3 &packed = (const PackedVector3 &)(v); \
    long lo, hi; \
    vu0_vnop(); \
    EE_LDL_LDR_MEM(lo, packed); \
    EE_LWL_LWR_MEM_HI(hi, packed); \
    EE_PCPYLD_INPLACE(hi, lo); \
    VU0_QMTC2_NI(hi, 16); \
} while (0)

#define STORE_VECTOR(v) do { \
    PackedVector3 *packed = (PackedVector3 *)&(v); \
    long lo, hi; \
    VU0_QMFC2_NI(lo, 16); \
    EE_PCPYUD(hi, lo, lo); \
    EE_SDL_SDR_MEM(*packed, lo); \
    EE_SWL_SWR_MEM_HI(*packed, hi); \
} while (0)

struct PackedQuad {
    long xy, zw;
} __attribute__((packed));

#define LOAD_QUAD(v) do { \
    const PackedQuad &packed = (const PackedQuad &)(v); \
    long lo, hi; \
    vu0_vnop(); \
    EE_LDL_LDR_MEM(lo, packed); \
    EE_LDL_LDR_MEM_HI(hi, packed); \
    EE_PCPYLD_INPLACE(hi, lo); \
    VU0_QMTC2_NI(hi, 16); \
} while (0)

#define STORE_QUAD(v) do { \
    PackedQuad *packed = (PackedQuad *)&(v); \
    long lo, hi; \
    VU0_QMFC2_NI(lo, 16); \
    EE_PCPYUD(hi, lo, lo); \
    EE_SDL_SDR_MEM(*packed, lo); \
    EE_SDL_SDR_MEM_HI(*packed, hi); \
} while (0)

// The model-view columns stay loaded in vf28..vf31.
#define ROTATE_VECTOR() VU0_ROTATE_MV16()
#define TRANSFORM_POINT() VU0_TRANSFORM_MV16_POINT()
#define TRANSFORM_QUAD() VU0_TRANSFORM_MV16_QUAD()

static inline float dot(const SceneVector &a, const SceneVector &b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

static inline int sameLength(float a, float b) {
    float difference = a - b;
    if (difference < 0.0f) difference = -difference;
    return difference < 0.01f;
}

static inline PglDisplayList *flareShape(void *model) {
    return model ? (PglDisplayList *)model : getTwelveVertexList();
}

extern "C" int projectFlareElement(FlareView *view, SceneVector *eye, SceneVector *screen,
                                   const SceneVector *point, float size, float range);
extern "C" float flareModelFacing(FlareClass *, const SceneVector *point,
                                  const SceneVector *direction, float exponent);
void setFlareProfile(FlareProfile *profile, float x, float y, float z, float size,
                     float u, float v, float r, float g, float b, float a, float intensity);

void setFlareReadbackMode(unsigned int param_0, unsigned int param_1) {
    *(unsigned int *)(unsigned char *)(param_0 + 2600) = param_1;
}

void FlareClass::addElement(const FlareElement *element) {
    FlareView *view = (FlareView *)this;
    if (view->elementCount >= 100) return;
    FlareLayer *layer = &layers[element->type];
    VisibleFlare *slot = &((VisibleFlare *)view->elements)[view->elementCount];
    SceneVector eye, screen;
    const SceneVector *point = &element->position; // its direction follows
    if (!projectFlareElement(view, &eye, &screen, point, layer->settings[FLARE_RING_RADIUS], layer->settings[FLARE_RANGE])) return;
    float facing = flareModelFacing(this, &eye, point + 1, layer->settings[FLARE_FACING_POWER]);
    if (facing < 0.0f)
        slot->visible = 0;
    else if (view->skipTest)
        slot->visible = 1;
    else
        slot->visible = testFlareSample(this, &screen, 1.0f, layer->settings[FLARE_TEST_INTENSITY]);
    slot->eye.x = eye.x;
    slot->eye.y = eye.y;
    slot->eye.z = eye.z;
    slot->facing = facing;
    slot->source = element;
    ++view->elementCount;
}

// Project a flare into clip units. Returns zero when it lies behind the eye,
// beyond its range, or wholly outside the view.
extern "C" int projectFlareElement(FlareView *view, SceneVector *eye, SceneVector *screen,
                                   const SceneVector *point, float size, float range) {
    LOAD_VECTOR(*point);
    TRANSFORM_POINT();
    STORE_VECTOR(*eye);
    float scale = -1.0f / eye->z;
    if (eye->z >= 0.0f || eye->z < -range) return 0;
    screen->x = eye->x * view->projection[0] * scale;
    screen->y = eye->y * view->projection[5] * scale;
    screen->z = -eye->z;
    scale *= size;
    SceneVector extent;
    extent.x = view->projection[0] * scale;
    extent.y = view->projection[5] * scale;
    if (screen->x - extent.x > 1.0f) return 0;
    if (screen->x + extent.x < -1.0f) return 0;
    if (screen->y - extent.y > 1.0f) return 0;
    if (screen->y + extent.y < -1.0f) return 0;
    return 1;
}

// The cosine between a flare's axis and the eye, raised to its falloff power.
// Minus one marks a flare that faces away.
extern "C" float flareModelFacing(FlareClass *, const SceneVector *point,
                                  const SceneVector *direction, float exponent) {
    int power = (int)(exponent + 0.5f);
    if (!power) return 1.0f;
    SceneVector normal;
    LOAD_VECTOR(*direction);
    ROTATE_VECTOR();
    STORE_VECTOR(normal);
    float cosine = EeMath::rsqrt(dot(normal, *point), dot(*point, *point));
    if (cosine < 0.0f) return -1.0f;
    float factor = cosine;
    for (int i = 0; i < power - 1; ++i) cosine *= factor;
    return cosine;
}

bool testFlarePoint(FlareClass *flare, const SceneVector *point, float size) {
    return projectFlarePoint(flare, point, size + size, 10.0f) != 0;
}

FlareStorage::FlareStorage() : FlareResources(dispatch) {
    aligned = (int *)(((int)storage + 63) & ~63);
    glare = readDatabaseFile(flareGlareImage(), 0, 0, 1, &databaseIoContext);
    relocateTexture(glare);
    model = (ModelPacket *)readDatabaseFile(flareBinFile(), 0, 0, 1, &databaseIoContext);
    model->fixup();
    reflection = readDatabaseFile(flareReflectionImage(), 0, 0, 1, &databaseIoContext);
    relocateTexture(reflection);
    buildRingList();
    buildGeneratedList();
    *aligned = 0;
    visible = 0;
    mode = 0;
    setFlareProfile((FlareProfile *)this, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f,
                    0.0f, 0.0f, 1000.0f, 0.0f);
    for (int i = 0; i < 8; ++i) {
        ((FlareClass *)this)->setLayer(i, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f,
                                      1.0f, 0.0f, 0.0f, 1000.0f, 0.0f, 0.0f);
        layers[i].phase = 0.0f;
    }
}

void destroyFlare(FlareClass *flare, int flags) {
    flare->dispatch = reinterpret_cast<const unsigned int *>(flareDispatch.slots);
    pdistd::free(flare->resources[3]);
    if (flare->resources[2]) pdistd::free(flare->resources[2]);
    if (flare->resources[1]) pdistd::free(flare->resources[1]);
    pdistd::free(flare->resources[0]);
    flare->surfaces[1].~Surface();
    flare->surfaces[0].~Surface();
    if (flags & 1) __builtin_delete(flare);
}

extern "C" void initializeFlareView(FlareView *view, Surface *source) {
    view->samples.setSize(64, 8);
    view->samples.setFormat(0);
    view->samples.allocate();
    view->target.setSize(64, 64);
    view->target.setFormat(0);
    view->target.allocate();
    float aspect = raceStartupFlags[0] ? FLARE_WIDE_ASPECT_RATIO : FLARE_ASPECT_RATIO;
    int base = source->base;
    int width = source->width;
    int height = source->getDisplayHeight();
    setupFlareStrip(&view->strip, aspect, base, width, height, view->samples.base, 8, view->target.base,
                    64, 64, (int)view->resources[0], (int)view->resources[2]);
    view->visible = 0;
    view->lightCount = 0;
    view->elementCount = 0;
    pglMatrixMode(PGL_PROJECTION);
    pglStoreMatrix(view->projection);
    pglMatrixMode(PGL_MODELVIEW);
    view->verticalScale = view->projection[5];
}

void setFlareProfile(FlareProfile *profile, float x, float y, float z, float size,
                     float u, float v, float r, float g, float b, float a, float intensity) {
    profile->settings[0] = x;
    profile->settings[1] = y;
    profile->settings[2] = z;
    profile->settings[3] = size * 8.0f;
    profile->settings[4] = u;
    profile->settings[5] = v;
    profile->settings[7] = r;
    profile->settings[8] = g;
    profile->settings[9] = b;
    profile->settings[10] = a;
    profile->settings[11] = intensity * 128.0f;
}

void FlareClass::setLayer(int index, float x, float y, float z, float size, float u, float v,
                          float power, float r, float g, float b, float a, float intensity, float period) {
    layers[index].settings[0] = x;
    layers[index].settings[1] = y;
    layers[index].settings[2] = z;
    layers[index].settings[3] = size * 10.0f;
    layers[index].settings[4] = u;
    layers[index].settings[6] = power;
    layers[index].settings[5] = v;
    layers[index].settings[7] = r;
    layers[index].settings[8] = g;
    layers[index].settings[9] = b;
    layers[index].settings[10] = a;
    layers[index].settings[11] = intensity * 128.0f;
    if (period == 0.0f)
        layers[index].rate = 0.0f;
    else
        layers[index].rate = 1.0f / period;
}

void finishFlarePass(FlareClass *flare, const SceneVector *position, float r, float g,
                     float b, float alpha, float radius) {
    finishFlareProjection(flare, position, r, g, b, alpha, radius);
}

void setFlareSource(FlareSource *source, const SceneVector *position, float x, float y,
                    float a, float b, float c, float d) {
    source->parameters[0] = a;
    source->position.x = position->x;
    source->position.y = position->y;
    source->position.z = position->z;
    source->parameters[1] = b;
    source->parameters[2] = c;
    source->parameters[3] = d;
    source->visible = projectFlareSource(source, &source->position, x, y) != 0;
}

// The same falloff for a direction already in eye space.
extern "C" float flareFacing(FlareClass *, const SceneVector *point,
                             const SceneVector *direction, float exponent) {
    int power = (int)(exponent + 0.5f);
    if (!power) return 1.0f;
    float cosine = EeMath::rsqrt(dot(*direction, *point), dot(*point, *point));
    if (cosine < 0.0f) return -1.0f;
    float factor = cosine;
    for (int i = 0; i < power - 1; ++i) cosine *= factor;
    return cosine;
}

// Queue a lamp's flare. An uneven lamp glows in every direction and is
// stretched along its projected axis.
void submitCarFlare(void *frame, CarLightEntry *light, float strength, int directional) {
    FlareView *view = (FlareView *)frame;
    if (view->lightCount >= 100) return;
    CarFlare *flare = &((CarFlare *)view->lights)[view->lightCount];
    const float *settings = view->lampLayer.settings;
    SceneVector eye, screen;
    float size = settings[FLARE_RING_RADIUS];
    if (light->width < light->height)
        size *= light->height;
    else
        size *= light->width;
    if (!projectFlareElement(view, &eye, &screen, &light->center, size, settings[FLARE_RANGE])) return;
    // VU0 stores populate this stack vector outside compiler alias tracking.
    volatile float normal[4];
    if (!sameLength(light->width, light->height)) {
        directional = 0;
        LOAD_QUAD(light->axis);
        TRANSFORM_QUAD();
        STORE_QUAD(normal);
        float length = normal[0] * normal[0] + normal[1] * normal[1];
        if (length == 0.0f) {
            flare->stretchX = light->width;
            flare->stretchY = 0.0f;
        } else {
            float scale = light->width - light->height + EeMath::rsqrt(light->height, length);
            flare->stretchX = normal[0] * scale;
            flare->stretchY = normal[1] * scale;
        }
    } else {
        flare->stretchX = 1.0f;
        flare->stretchY = 1.0f;
    }
    LOAD_VECTOR(light->direction);
    ROTATE_VECTOR();
    STORE_VECTOR(normal);
    float facing = -1.0f;
    if (directional)
        facing = flareFacing((FlareClass *)view, &eye, (const SceneVector *)normal, light->falloff);
    if (facing < 0.0f)
        flare->visible = 0;
    else if (view->skipTest)
        flare->visible = 1;
    else
        flare->visible = testFlareSample((FlareClass *)view, &screen, 1.0f, settings[FLARE_TEST_INTENSITY]);
    LOAD_VECTOR(light->position);
    TRANSFORM_POINT();
    STORE_VECTOR(flare->eye);
    flare->source = light;
    flare->intensity = facing * strength;
    flare->depth = normal[2] * -0.5f;
    ++view->lightCount;
}

void finishFlareReadback(FlareReadback *pass) {
    pass->target.release();
    pass->sampleCount = pass->position;
    if (!pass->sampleCount && !pass->glareCount && !pass->flareCount) {
        pass->source.release();
        return;
    }
    gVramPool.flush();
    readDisplayStrip(reinterpret_cast<ReadbackStrip *>(pass), pass->pixels);
    pass->source.release();
}

// Draw everything queued this frame: the light source, the car lamps and the
// flares placed on the course. Brightness falls off with distance.
void drawFlares(FlareView *view) {
    if (!view->sampleCount && !view->lightCount && !view->elementCount) return;
    pglEnable(PGL_CLIP);
    pglDisable(PGL_DEPTH_TEST);
    pglDisable(PGL_CULL_FACE);
    pglDisable(PGL_ALPHA_TEST);
    pglDisable(PGL_DESTINATION_ALPHA_TEST);
    pglAlphaFunc(PGL_BLEND_ADD, 0.0f);
    if (view->visible && view->mode == 0)
        gVramPool.uploadTexTable((TexTable *)view->resources[0]);
    if (view->visible) {
        PglDisplayList *shape = getQuadList();
        switch (view->mode) {
        case 1:
            shape = getGeneratedList();
            break;
        case 2:
            shape = getRingList();
            break;
        }
        drawFlareBillboard(&view->strip, &view->sourcePosition, shape, view->sourceRadius,
                           view->sourceColor[0], view->sourceColor[1], view->sourceColor[2]);
    }
    if (view->resources[2] && (view->lightCount || view->elementCount))
        gVramPool.uploadTexTable((TexTable *)view->resources[2]);

    int i;
    pglPushMatrix();
    for (i = 0; i < view->lightCount; ++i) {
        PglDisplayList *shape = flareShape(view->resources[1]);
        const float *settings = view->lampLayer.settings;
        CarFlare *flare = &((CarFlare *)view->lights)[i];
        float distance = -flare->eye.z;
        float scale = 1.0f / (distance * distance * settings[FLARE_SQUARED] + distance * settings[FLARE_LINEAR] + settings[FLARE_CONSTANT]);
        float r = flare->source->color[0] * view->lampLayer.settings[FLARE_RED] * scale;
        float g = flare->source->color[1] * view->lampLayer.settings[FLARE_GREEN] * scale;
        float b = flare->source->color[2] * view->lampLayer.settings[FLARE_BLUE] * scale;
        if (!flare->visible && !sameLength(flare->source->width, flare->source->height)) {
            // A hidden uneven lamp leaves only its stretched glow.
            float length = EeMath::rsqrt(flare->source->height, flare->stretchX * flare->stretchX
                                                                    + flare->stretchY * flare->stretchY);
            float axes[4];
            float x = flare->stretchX * settings[FLARE_RING_RADIUS];
            float y = flare->stretchY * settings[FLARE_RING_RADIUS];
            axes[0] = x;
            axes[1] = y;
            axes[2] = -y * length;
            axes[3] = x * length;
            drawProjectedFlare(&view->strip, &flare->eye, axes, flare->depth, r, g, b,
                               view->lampLayer.settings[FLARE_RING_ALPHA]);
        } else {
            int flags = flare->visible != 0;
            if (view->skipTest) flags += 2;
            drawFlareLayers(&view->strip, flags, &flare->eye, shape, flare->depth, r, g, b, flare->intensity,
                            settings[FLARE_RADIUS] * flare->source->width, view->lampLayer.settings[FLARE_RING_ALPHA],
                            settings[FLARE_RING_RADIUS] * flare->source->width);
        }
    }
    pglPopMatrix();

    pglPushMatrix();
    for (i = 0; i < view->elementCount; ++i) {
        PglDisplayList *shape = flareShape(view->resources[1]);
        VisibleFlare *flare = &((VisibleFlare *)view->elements)[i];
        FlareLayer *layer = &view->layers[flare->source->type];
        float distance = -flare->eye.z;
        float scale = 1.0f / (distance * distance * layer->settings[FLARE_SQUARED] + distance * layer->settings[FLARE_LINEAR]
                              + layer->settings[FLARE_CONSTANT]);
        if (layer->rate > 0.0f)
            scale *= raceCosine((layer->phase + flare->source->phase) * 6.2831855f) * 0.5f + 0.5f;
        int flags = flare->visible != 0;
        if (view->skipTest) flags += 2;
        float r = layer->settings[FLARE_RED] * scale;
        float g = layer->settings[FLARE_GREEN] * scale;
        float b = layer->settings[FLARE_BLUE] * scale;
        drawFlareLayers(&view->strip, flags, &flare->eye, shape, 0.5f, r, g, b, flare->facing,
                        layer->settings[FLARE_RADIUS], layer->settings[FLARE_RING_ALPHA], layer->settings[FLARE_RING_RADIUS]);
    }
    pglPopMatrix();
    pglEnable(PGL_CULL_FACE);
}

void FlareClass::advance(float delta) {
    for (int i = 0; i < 8; ++i) {
        layers[i].phase += layers[i].rate * delta;
        if (layers[i].phase > 1.0f)
            layers[i].phase -= 1.0f;
    }
}

void FlareClass::configure(float r, float g, float b, float a, float x, float y, float z) {
    rgb[0] = r * 128.0f;
    rgb[1] = g * 128.0f;
    rgb[2] = b * 128.0f;
    parameters[0] = a;
    parameters[1] = x;
    parameters[2] = y;
    parameters[3] = z;
}

void beginMeterStrips(MeterStripSource *source) {
    pglDisable(4);
    pglEnable(6);
    pglEnable(5);
    pglEnable(2);
    pglDepthMask(0);
    pglAlphaFunc(104, 1.0f);
    pglDisable(15);
    pglTexParameter(0, 1);
    pglTexParameter(1, 0);
    gVramPool.uploadTexTable(source->textures);
    useStripTexture(source->textures->entries);
    pglPushMatrix();
    pglLoadIdentity();
    beginHudStrips();
    pglPopMatrix();
}

// Transforms a flare's position and axis through the active VU0 model-view
// matrix ($vf28-$vf31), computes facing attenuation, and appends a four-vertex strip.
extern "C" void drawFlareStrip(void *ctx_p, void *obj_p, float intensity) {
    struct Quad16 {
        unsigned char b[16];
    };
    struct Ctx {
        unsigned char pad[0x23e0];
        float r_scale;
        float g_scale;
        float b_scale;
        float w_max;
        float w_min;
        float top;
        float bot;
    };
    struct Obj {
        unsigned char pad_00[0x20];
        long dir_lo __attribute__((packed));
        long dir_hi __attribute__((packed));
        float px, py, pz;
        unsigned int pad_3c;
        float scale_w;
        unsigned char pad_44[0x14];
        float r, g, b;
    };
    Ctx *ctx = (Ctx *)ctx_p;
    Obj *obj = (Obj *)obj_p;
    volatile float pos[4];
    volatile float dir[4];
    float z;
    float dotVal, len2, ndotl;
    float inv_z, sx, sy;
    float *verts;
    unsigned int *cols;
    float w, top, bot;
    float fr, fg, fb;
    unsigned int color;

    pglPushMatrix();
    translateModel(obj->px, obj->py, obj->pz);
    /* VU0 modelview translation in vf31 gives view-space origin; vf28..vf31 transform the facing direction. */
    vu0_vnop();
    {
        long pos_lo, pos_hi;
        VU0_QMFC2_NI(pos_lo, 31);
        EE_PCPYUD(pos_hi, pos_lo, pos_lo);
        EE_SDL_SDR_MEM(*(Quad16 *)pos, pos_lo);
        EE_SDL_SDR_MEM_HI(*(Quad16 *)pos, pos_hi);
    }

    z = pos[2] + 0.5f;
    if (z > 0.0f) {
        pglPopMatrix();
        return;
    }

    {
        long lo = obj->dir_lo;
        long hi = obj->dir_hi;
        EE_PCPYLD_INPLACE(hi, lo);
        VU0_QMTC2_NI(hi, 16);
        VU0_TRANSFORM_MV16_QUAD();
        VU0_QMFC2_NI(hi, 16);
        EE_PCPYUD(lo, hi, hi);
        EE_SDL_SDR_MEM(*(Quad16 *)dir, hi);
        EE_SDL_SDR_MEM_HI(*(Quad16 *)dir, lo);
    }

    dotVal = dir[0] * pos[0] + dir[1] * pos[1] + dir[2] * pos[2];
    len2 = pos[0] * pos[0] + pos[1] * pos[1] + pos[2] * pos[2];
    ndotl = ee_rsqrt_s_nv(dotVal, len2);
    if (ndotl < 0.0f) {
        pglPopMatrix();
        return;
    }

    intensity *= ndotl;
    inv_z = z / pos[2];
    sx = pos[0] * inv_z;
    sy = pos[1] * inv_z;

    verts = allocateHudVertices(3);
    cols = (unsigned int *)allocateHudVertices(1);
    pglLoadIdentity();

    w = ((ctx->w_max - ctx->w_min) * ndotl + ctx->w_min) * obj->scale_w;
    top = ctx->top;
    bot = ctx->bot;
    if (obj->py < top)
        top = obj->py;

    verts[0] = sx + w;
    verts[1] = sy + top;
    verts[2] = z;
    verts[3] = sx - w;
    verts[4] = sy + top;
    verts[5] = z;
    verts[6] = sx + w;
    verts[7] = sy - bot;
    verts[8] = z;
    verts[9] = sx - w;
    verts[10] = sy - bot;
    verts[11] = z;

    fr = obj->r * intensity * ctx->r_scale;
    fg = obj->g * intensity * ctx->g_scale;
    fb = obj->b * intensity * ctx->b_scale;
    if (fr > 255.0f)
        fr = 255.0f;
    if (fg > 255.0f)
        fg = 255.0f;
    if (fb > 255.0f)
        fb = 255.0f;

    color = (int)fr | ((int)fg << 8) | ((int)fb << 16);
    cols[3] = color;
    cols[2] = color;
    cols[1] = color;
    cols[0] = color;

    appendModelStrip(verts, 0, cols, (void *)flareStripCoordinates, 4, 0);
    pglPopMatrix();
}

extern "C" void finishMeterStrips() {
    pglPushMatrix();
    pglLoadIdentity();
    endHudStrips();
    pglPopMatrix();
    pglDepthMask(1);
    pglEnable(15);
}

int flareFallback() {
    return 0;
}

void setFlareMode(FlareState *flare, int mode) {
    flare->mode = mode;
}

extern "C" void *flareClassTypeInfo() __asm__("__tf10FlareClass");
extern "C" void *flareClassTypeInfo() {
    if (!flareClassTypeInfoObj[0])
        __rtti_user(flareClassTypeInfoObj, flareDispatch.className);
    return flareClassTypeInfoObj;
}
