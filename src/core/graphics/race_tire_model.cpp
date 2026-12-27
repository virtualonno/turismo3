#ifdef __GNUG__
#pragma implementation "RaceTireModel.h"
#endif
#include "gt3/compiler.h"
#include "ps2_hw.h"
#include "core/graphics/surface.h"
#include "core/graphics/ee_math.h"
#include "core/graphics/pgl_state.h"
#include "core/graphics/tire_model.h"
#include "core/graphics/model_resource.h"
#include "core/graphics/pgl_matrix.h"
#include "core/graphics/pgl_project.h"
#include "core/graphics/rebase.h"
#include "core/graphics/tire_resources.h"
#include "core/graphics/vram.h"
#include "core/graphics/vram_texture_buffer.h"
#include "core/system/pdi_math.h"
#include "core/system/pdistd_heap.h"

struct TireModelState;

// The race's view of RaceTirePacket, with the callback's virtual table and level of detail.
struct TireDetailPacket {
    TirePacket packet;
    int hasFace;        // draws the brake behind the wheel
    int flatWheel;      // a flat face stands in for the wheel's model
    TireModelState *model;
    PglDisplayList *variantFace, *face;
    int callback, detail;

    TStripChunk *buildFaces(TStripChunk *buffer);
    void draw(int pass, float radians, float speed, float blend);
    void rotateFace(float radians);
    void rotateVariant(float radians);
    void prepareTread(Surface *, int pass, float blend);
    void prepareWheel(Surface *, VramTextureBuffer *, int pass, float blend);

    void configure(TireModelState *model, int count, int beveled, int tread, int inner, int detail,
                   float axleStart);
    int setPass(int pass);
    void buildInner(TStripBuilder *, const TirePoint *);
    void appendInner(TStripBuilder *);

    void buildStrip(TStripBuilder *builder, const TirePoint *ring);
    void appendDetail(TStripBuilder *builder);
};

// The race's view of RaceTireModel.
struct TireModelState {
    TireModelBase base;
    TireDetailPacket packets[3];    // one per level of detail
    int tireIndex, variantIndex;    // the brake disc, and its caliper or a negative number
    float faceRadius;               // of the disc
    float faceOffset;               // of the disc, from the middle of the tire towards the car
    float variantAngle;             // of the caliper around the disc, in radians

    void configure(int tire, int variant, float radius, float offset, float degrees);
    int hasVariant() const;
    TireVariant *variant() const;
    float projectedSize() const;
    void drawWheel(float toe, float camber, float rotation, int level, float speed, int pass, float blend);
    int detailLevel() const;
    TStripChunk *build(TStripChunk *buffer);
};

#define RACE_TIRE_MODEL_OWNER
#include "game/RaceTireModel.h"

struct DatabaseIoContext;
extern DatabaseIoContext databaseIoContext;
extern "C" int readDatabaseFile(const char *, void *, int, int, DatabaseIoContext *);
extern "C" void drawWheelInstance(TireModelBase *instance);
extern "C" void useWheelTexture(TireShape *shape);
void drawFallbackTireStrip();

TireResources *tireResources = 0;
int tireTextureLoaded = 0;
static VramTextureBuffer tireTextureBuffer;

extern const float tireDetailVertices[6][3] __attribute__((aligned(16))) = {
    {0.0f, -0.5773505f,  1.0000004f}, {0.0f, 0.5773505f,  1.0000004f},
    {0.0f, -1.154701f,   0.0f},       {0.0f, 1.154701f,   0.0f},
    {0.0f, -0.5773505f, -1.0000004f}, {0.0f, 0.5773505f, -1.0000004f}
};

struct TireFacePacket {
    TirePacket packet;
    int hasFace, flatWheel;
    TireModelBase *model;
};

void appendTireFace(TireFacePacket *, TStripBuilder *);
void appendRotatedTireFace(TireFacePacket *, TStripBuilder *);

extern "C" void fixupTireResources(TireResources *resources) {
    int delta = (unsigned)resources - resources->base;
    resources->base = (unsigned)resources;
    if (resources->textures) {
        REBASE_OPTIONAL(TexTable *, resources->textures);
        relocateTexture(resources->textures);
    }
    REBASE_OPTIONAL(TireProfile *, resources->profiles);
    REBASE_OPTIONAL(TireVariant *, resources->variants);
}

int TireTextures::upload() {
    return gVramPool.uploadTexTable(textures);
}

RaceTireModel::RaceTireModel() {}

RaceTireModel::~RaceTireModel() {}

extern "C" void loadTireResources(const char *path) {
    if (!tireResources) {
        tireResources = (TireResources *)readDatabaseFile(path, 0, 0, 1, &databaseIoContext);
        fixupTireResources(tireResources);
    }
}

void releaseTireResources() {
    if (tireResources)
        pdistd::free(tireResources);
    tireResources = 0;
}

void TireModelState::configure(int tire, int variant, float radius, float offset, float degrees) {
    tireIndex = tire - 1;
    variantIndex = variant - 2;
    faceRadius = radius;
    faceOffset = offset;
    variantAngle = degrees * 0.017453292f;
}

static const int raceTireSegments[3] = {18, 12, 8};
static const int raceTireBevels[3] = {1, 1, 0};
static const int raceTireTreads[3] = {1, 0, 0};
static const int raceTireInnerWalls[3] = {1, 1, 0};
static const int raceTireDetails[3] = {0, 1, 2};
static const float raceTireOffsets[3] = {-0.004f, -0.004f, -0.004f};

TStripChunk *TireModelState::build(TStripChunk *buffer) {
    for (int i = 0; i < 3; ++i) {
        packets[i].configure(this, raceTireSegments[i], raceTireBevels[i],
                             raceTireTreads[i], raceTireInnerWalls[i], raceTireDetails[i],
                             raceTireOffsets[i]);
        buffer = static_cast<TirePacket *>(&packets[i].packet)->buildPacket(buffer);
    }
    return buffer;
}

// Reads one row of the current matrix once VU0 is idle.
#define READ_ROW(row, out) do { \
    long xy, zw; \
    vu0_vnop(); \
    VU0_QMFC2_NI(xy, row); \
    EE_PCPYUD(zw, xy, xy); \
    EE_SDL_SDR_MEM((out)[0], xy); \
    EE_SDL_SDR_MEM((out)[2], zw); \
} while (0)

float TireModelState::projectedSize() const {
    float position[4], axis[4];
    READ_ROW(31, position);
    float depth = -position[2];
    pglMatrixMode(PGL_PROJECTION);
    READ_ROW(28, axis);
    pglMatrixMode(PGL_MODELVIEW);
    return axis[0] * base.tire.boundRadius / depth;
}

int TireModelState::detailLevel() const {
    float size = projectedSize();
    if (size > 0.09f) return 0;
    if (size > 0.03f) return 1;
    if (size > 0.015f) return 2;
    return 3;
}

void drawSimpleTire(const TireDimensions *tire, float toe, float camber, float rotation);

void TireModelState::drawWheel(float toe, float camber, float rotation, int level,
                               float speed, int pass, float blend) {
    int force = level == 0;
    if (level < 0) level = detailLevel();
    if (level >= 3) {
        drawSimpleTire(&base.tire, toe, camber, rotation);
        return;
    }
    if (!packets[level].packet.built) return;
    pglPushMatrix();
    float radians = rotation * 0.017453292f;
    int right = base.tire.wheel & 1;
    gt2k_menu::setCameraParamFloat(toe + (right ? 180.0f : 0.0f));
    pglRotateZ(camber);
    if (force) base.show();
    else if (!static_cast<TireModelBase *>(&base)->update()) {
        pglPopMatrix();
        return;
    }
    if (!right) rotation = -rotation;
    pglRotateX(rotation);
    if (!base.tire.enabled) pglDisable(PGL_CLIP);
    pglDisable(PGL_ALPHA_TEST);
    pglDisable(PGL_DESTINATION_ALPHA_TEST);
    pglEnable(PGL_DEPTH_TEST);
    pglTexEnv(PGL_MODULATE);
    pglDepthMask(1);
    setHudWriteMask(~0u);
    packets[level].draw(pass, radians, speed, blend);
    pglEnable(PGL_CLIP);
    pglDepthMask(1);
    setHudWriteMask(~0u);
    pglPopMatrix();
    if ((base.tire.shape->flags >> 1) & 1) return;
    if (level < 3 && raceTireTreads[level] && base.tire.hasModel) {
        pglPushMatrix();
        gt2k_menu::setCameraParamFloat(right ? 180.0f : 0.0f);
        pglRotateZ(camber);
        setHudWriteMask(0xffffff);
        packets[level].packet.drawTreadOverlay();
        setHudWriteMask(~0u);
        pglPopMatrix();
    }
}

void drawSimpleTire(const TireDimensions *tire, float toe, float camber, float rotation) {
    pglPushMatrix();
    int right = tire->wheel & 1;
    gt2k_menu::setCameraParamFloat(toe + (right ? 180.0f : 0.0f));
    pglRotateZ(camber);
    if (!right) rotation = -rotation;
    pglRotateX(rotation);
    pglDisable(PGL_ALPHA_TEST);
    pglDisable(PGL_DESTINATION_ALPHA_TEST);
    pglEnable(PGL_DEPTH_TEST);
    translateModel(-tire->width * 0.5f, 0.0f, 0.0f);
    scaleModel(tire->width, tire->treadRadius, tire->treadRadius);
    drawFallbackTireStrip();
    pglPopMatrix();
}

void uploadTireTexture() {
    TexTable *table = *(TexTable **)((char *)tireResources + 16);
    tireTextureBuffer.upload(table);
    tireTextureLoaded = 1;
}

void releaseTireTexture() {
    tireTextureBuffer.release();
    tireTextureLoaded = 0;
}

RaceTirePacket::RaceTirePacket() {
    flatWheel = 0;
    hasFace = 1;
    callback.detail = 0;
    variantFace = 0;
    face = 0;
    model = 0;
}

RaceTirePacket::~RaceTirePacket() {}

void TireDetailPacket::configure(TireModelState *model, int count, int beveled,
                                 int tread, int inner, int detail, float axleStart) {
    packet.setupPacket(axleStart, &model->base.tire, count, beveled, inner, tread);
    this->model = model;
    hasFace = inner;
    this->detail = detail;
    if (detail == 2) flatWheel = 1;
    else flatWheel = 0;
}

void TireDetailPacket::draw(int pass, float radians, float speed, float blend) {
    TireModelState *model = this->model;
    pglPushMatrix();
    pglEnable(14);
    pglEnable(PGL_NORMAL_SCALE);
    translateModel(-model->base.tire.width * 0.5f, 0.0f, 0.0f);
    int previous = pglGetDrawMode();
    int mirrored = model->base.tire.layout->mirrored(model->base.tire.wheel);
    float radius = model->base.tire.outerRadius;
    pglSetScale(radius, radius, radius);
    if (mirrored) {
        scaleModel(1.0f, 1.0f, -1.0f);
        pglSetDrawMode(previous == 1 ? 2 : 1);
    }
    packet.bindStripCallback();
    Surface wheel;
    VramTextureBuffer textures;
    if (model->base.tire.hasModel)
        prepareWheel(&wheel, &textures, pass, blend);
    {
        Surface tread;
        prepareTread(&tread, pass, blend);
        setHudWriteMask(0xffffff);
        pgluCallTstrip(packet.lists[0]);
    }
    if (hasFace && model->base.tire.hasModel) {
        if (!tireTextureLoaded) tireResources->upload();
        rotateFace(radians);
        useStripTexture(tireResources->textures->entries + (tireResources->tireBase + model->tireIndex));
        pglEnable(PGL_ALPHA_TEST);
        setModelBlendFactors(PGL_GREATER, 64);
        pgluCallTstrip(face);
        if (variantFace && model->variantIndex >= 0) {
            rotateVariant(radians);
            useStripTexture(tireResources->textures->entries + (tireResources->variantBase + model->variantIndex));
            setModelBlendFactors(PGL_GREATER, 127);
            setModelBlendMode(PGL_COLOR_ONLY);
            pglAlphaFunc(PGL_BLEND_ALPHA, 1.0f);
            pgluCallTstrip(variantFace);
            setModelBlendMode(PGL_KEEP);
        }
    }
    pglAlphaFunc(PGL_BLEND_ADD_FIXED, speed);
    pglDisable(PGL_ALPHA_TEST);
    pgluCallTstrip(packet.lists[1]);
    pglDepthMask(1);
    setModelBlendFactors(PGL_GREATER, 32);
    if (model->base.tire.hasModel && !flatWheel) {
        setHudWriteMask(~0u);
        ModelSet::setRenderMode((int)&callback);
        drawWheelInstance(&model->base);
        ModelSet::setRenderMode(0);
    }
    pglSetDrawMode(previous);
    pglDisable(PGL_NORMAL_SCALE);
    pglDisable(14);
    pglPopMatrix();
}

static inline int reverseFace(TireModelState *model) {
    int wheel = model->base.tire.wheel;
    int odd = wheel & 1;
    int mirrored = model->base.tire.layout->mirrored(wheel);
    int reverse = odd != 0;
    return mirrored ? (reverse ^ 1) != 0 : reverse != 0;
}

// The brake stands still while the wheel turns, so its corners are turned back.
void TireDetailPacket::rotateFace(float radians) {
    TireModelState *model = this->model;
    int flip = reverseFace(model);
    float s, c;
    sinCosPair(-radians, &s, &c);
    float inverse = 1.0f / model->base.tire.outerRadius;
    float scale = inverse * model->faceRadius;
    float x = (model->faceOffset + model->base.tire.width * 0.5f) * inverse;
    s *= scale;
    c *= scale;
    if (flip) s = -s;
    float *p = pglReservePositions(4);
    p[0] = x; p[1] = s + c; p[2] = c - s;
    p[3] = x; p[4] = -s + c; p[5] = -c - s;
    p[6] = x; p[7] = s - c; p[8] = c + s;
    p[9] = x; p[10] = -s - c; p[11] = -c + s;
}

static inline TireVariant *selectVariant(const TireModelState *model) {
    if (model->variantIndex < 0)
        return 0;
    return &tireResources->variants[model->variantIndex];
}

void TireDetailPacket::rotateVariant(float radians) {
    TireModelState *model = this->model;
    int flip = reverseFace(model);
    float s, c;
    sinCosPair(-(radians + model->variantAngle), &s, &c);
    TireVariant *variant = selectVariant(model);
    float halfY = variant->halfHeight, halfZ = variant->halfWidth;
    float inverse = 1.0f / model->base.tire.outerRadius;
    float scale = inverse * model->faceRadius;
    float x = (model->faceOffset + model->base.tire.width * 0.5f - 0.005f) * inverse;
    s *= scale;
    c *= scale;
    float centerY = variant->centerY, centerZ = variant->centerZ;
    if (flip) {
        s = -s;
        centerY = -centerY;
    }
    float *p = pglReservePositions(4);
    float y, z;
    y = centerY + halfY; z = centerZ + halfZ;
    p[0] = x; p[1] = y * s + z * c; p[2] = y * c - z * s;
    y = centerY - halfY; z = centerZ + halfZ;
    p[3] = x; p[4] = y * s + z * c; p[5] = y * c - z * s;
    y = centerY + halfY; z = centerZ - halfZ;
    p[6] = x; p[7] = y * s + z * c; p[8] = y * c - z * s;
    y = centerY - halfY; z = centerZ - halfZ;
    p[9] = x; p[10] = y * s + z * c; p[11] = y * c - z * s;
}

// The tread texture wraps every 2048 sixteenths of a texel.
static const float treadUnitsPerRadian = 2048.0f / 6.2831855f;

// Scrolls copies of the tread over each other to blur it along the rolling direction.
void TireDetailPacket::prepareTread(Surface *surface, int pass, float blend) {
    TireModelState *model = this->model;
    model->base.tire.shape->upload();
    useWheelTexture(model->base.tire.shape);
    if (!tireProfileVisible(&model->base.tire) || pass <= 0 || blend == 0.0f || detail >= 2) return;
    pglPushAttrib(PGL_TARGET_BITS);
    surface->setFormat(0);
    surface->setSize(128, 64);
    surface->allocate();
    surface->bindDraw();
    surface->bindDraw();
    pglDisable(PGL_BLEND);
    pglDisable(PGL_DEPTH_TEST);
    pglDisable(PGL_FOG);
    pglDepthMask(0);
    pglAlphaFunc(PGL_BLEND_FIXED, 0.5f);
    float shift = blend * 0.5f;
    shift *= model->base.tire.shape->span * treadUnitsPerRadian;
    if (model->base.tire.wheel & 1) shift = -shift;
    pglColor4f(1.0f, 1.0f, 1.0f, 1.0f);
    pglDisable(PGL_BLEND);
    pglTexRectf(0.0f, 0.0f, 128.0f, 64.0f, 0.0f, 0.0f, 128.0f, 64.0f);
    surface->bindTexture();
    pglTexParameter(PGL_WRAP_U, PGL_REPEAT);
    pglTexParameter(PGL_WRAP_V, PGL_CLAMP);
    for (int copies = 2; copies < pass; copies *= 2) {
        shift *= 0.5f;
        float u = ((int)shift & 2047) * 0.0625f;
        pglEnable(PGL_BLEND);
        pglTexRectf(0.0f, 0.0f, 128.0f, 64.0f, u, 0.0f, u + 128.0f, 64.0f);
    }
    pglPopAttrib();
    pglTexParameter(PGL_WRAP_U, PGL_REPEAT);
    pglTexParameter(PGL_WRAP_V, PGL_CLAMP);
    pglEnable(PGL_DEPTH_TEST);
    pglDepthMask(1);
}

// Draws the wheel texture turned about its center, at twice its height, below the resolved image.
void drawTurnedWheel(float radians, float size, float extent, float offset) {
    float half = size * 0.5f;
    float s, c;
    sinCosPair(radians, &s, &c);
    s *= half;
    c *= half;
    float e = c + s;
    float d = c - s;
    float vertices[8] = {
        half - d, size + (half - e) * 2.0f + offset,
        half + e, size + (half - d) * 2.0f + offset,
        half + d, size + (half + e) * 2.0f + offset,
        half - e, size + (half + d) * 2.0f + offset,
    };
    float texels[8] = { 0.0f, 0.0f, extent, 0.0f, extent, extent, 0.0f, extent };
    pgluDrawScreenFan(vertices, texels, 0, 4);
}

// Averages turned copies of the wheel texture into a spin blur.
void TireDetailPacket::prepareWheel(Surface *surface, VramTextureBuffer *textures, int pass, float blend) {
    TireModelState *model = this->model;
    int slot = detail;
    slot += model->base.tire.layout->axle(model->base.tire.wheel) * 3;
    TexTable *texture = 0;
    // Without spin blur, a wheel turning over three degrees per step uses its blurred texture.
    if (pass < 0 && (blend > 0.05235988f || blend < -0.05235988f)) {
        ModelResource *resource = model->base.tire.layout->resource;
        texture = (TexTable *)(resource->textureVariants ? resource->textureVariants[slot][2] : resource->textures[2]);
    }
    if (!texture) {
        ModelResource *resource = model->base.tire.layout->resource;
        texture = (TexTable *)(resource->textureVariants ? resource->textureVariants[slot][1] : resource->textures[1]);
        if (!texture) return;
    }
    PglTexture *output = getAlternateTextures() + 1;
    int variant = model->base.tire.layout->variant(model->base.defaultVariant, model->base.tire.wheel);
    if (variant >= 0) changeTextureVariant((TexSlot *)texture, variant);
    if (pass <= 0 || blend == 0.0f) {
        textures->upload(texture);
        *output = *texture->entries;
    } else {
        pglPushAttrib(PGL_TARGET_BITS);
        float angle = blend * 0.5f;
        // TW, the log2 width in the first entry's TEX0 word.
        const unsigned long *registers = (const unsigned long *)texture->entries;
        int extent = 1 << ((registers[0] >> 26) & 15);
        int size = 64;
        if (extent < size) size = extent;
        surface->setFormat(0);
        surface->setSize(size, size * 3);
        surface->allocate();
        surface->bindDraw();
        gVramPool.uploadTexTable(texture);
        useStripTexture(texture->entries + 1);
        pglDisable(PGL_BLEND);
        pglDisable(PGL_DEPTH_TEST);
        pglDisable(PGL_ALPHA_TEST);
        pglDisable(PGL_DESTINATION_ALPHA_TEST);
        pglDepthMask(0);
        pglColor4f(1.0f, 1.0f, 1.0f, 1.0f);
        pglTexParameter(PGL_MAG_FILTER, PGL_LINEAR);
        pglTexParameter(PGL_MIN_FILTER, PGL_LINEAR);
        if (model->base.tire.wheel & 1) angle = -angle;
        drawTurnedWheel(0.0f, size, extent, 0.0f);
        pglDrawMode(PGL_MASK_EVEN_LINES);
        drawTurnedWheel(angle, size, extent, 1.0f);
        pglDrawMode(PGL_MASK_NONE);
        surface->bindTexture();
        pglTexRectf(0.0f, 0.0f, size, size, 0.0f, size + 0.5f, size, size * 3 + 0.5f);
        pglTexFlush();
        for (int copies = 2; copies < pass;) {
            drawTurnedWheel(0.0f, size, size, 0.0f);
            angle *= 0.5f;
            copies *= 2;
            pglDrawMode(PGL_MASK_EVEN_LINES);
            drawTurnedWheel(angle, size, size, 1.0f);
            pglDrawMode(PGL_MASK_NONE);
            pglTexRectf(0.0f, 0.0f, size, size, 0.0f, size + 0.5f, size, size * 3 + 0.5f);
            pglTexFlush();
        }
        pglPopAttrib();
        pglDepthMask(1);
        pglEnable(PGL_DEPTH_TEST);
        surface->getTexture(output);
        pglTextureSize(output, size, size);
    }
}

static const PglMaterial tireDetailMaterial = {
    {1.0f, 1.0f, 1.0f, 1.0f},
    {1.0f, 1.0f, 1.0f, 1.0f}
};

int TireDetailPacket::setPass(int pass) {
    if (packet.TirePacket::prepareStripPass(pass)) return 1;
    switch (pass) {
    case TIRE_WHEEL_FACE:
        useStripMaterial(const_cast<PglMaterial *>(&tireDetailMaterial));
        useStripTexture(getAlternateTextures() + 1);
        return 1;
    case TIRE_ADDED_FACE:
        useStripTexture(tireResources->textures->entries + tireResources->commonTexture);
        pglDepthMask(0);
        return 1;
    }
    return 0;
}

TStripChunk *TireDetailPacket::buildFaces(TStripChunk *buffer) {
    TireModelState *model = this->model;
    TStripBuilder builder(packet.TirePacket::buildPacket(buffer));
    if (hasFace) {
        builder.setState(TIRE_PLAIN);
        builder.setPrimFlags(GS_PRIM_TRIANGLE_STRIP | GS_PRIM_IIP | GS_PRIM_TME | GS_PRIM_FGE);
        appendTireFace((TireFacePacket *)this, &builder);
        face = builder.finish(1, 0);
    }
    if (hasFace && model->variantIndex >= 0) {
        builder.setState(TIRE_PLAIN);
        builder.setPrimFlags(GS_PRIM_TRIANGLE_STRIP | GS_PRIM_IIP | GS_PRIM_TME | GS_PRIM_FGE | GS_PRIM_ABE);
        appendRotatedTireFace((TireFacePacket *)this, &builder);
        variantFace = builder.finish(1, 0);
    }
    return builder.cursor;
}

void TireDetailPacket::buildStrip(TStripBuilder *builder, const TirePoint *ring) {
    packet.TirePacket::buildOuterStrips(builder, ring);
    if (flatWheel) {
        builder->setState(TIRE_WHEEL_FACE);
        builder->setPrimFlags(GS_PRIM_TRIANGLE_STRIP | GS_PRIM_IIP | GS_PRIM_TME | GS_PRIM_FGE);
        appendDetail(builder);
    }
}

void TireDetailPacket::buildInner(TStripBuilder *builder, const TirePoint *ring) {
    TireModelState *model = this->model;
    packet.TirePacket::buildInnerStrips(builder, ring);
    if (hasFace && (tireResources->profiles[model->tireIndex].flags & 1)) {
        builder->setState(TIRE_ADDED_FACE);
        builder->setPrimFlags(GS_PRIM_TRIANGLE_STRIP | GS_PRIM_IIP | GS_PRIM_TME | GS_PRIM_ABE);
        appendInner(builder);
    }
}

static const float tireFaceCorners[4][3] __attribute__((aligned(16))) = {
    { 0.0f, 1.0f, 1.0f },
    { 0.0f, 1.0f, -1.0f },
    { 0.0f, -1.0f, 1.0f },
    { 0.0f, -1.0f, -1.0f },
};
static const float tireDetailNormal[3] = {-1.0f, 0.0f, 0.0f};

void TireDetailPacket::appendDetail(TStripBuilder *builder) {
    builder->endStrip();
    const float (*point)[3] = tireDetailVertices;
    const float *coordinates = &tireDetailVertices[0][1];
    for (int i = 0; i < 6; ++point, coordinates += 3, ++i) {
        float uv[2];
        uv[0] = coordinates[1] * 0.5f + 0.5f;
        uv[1] = 0.5f - coordinates[0] * 0.5f;
        builder->addVertex((*point), tireDetailNormal, uv, 0);
    }
    builder->endStrip();
}

template<bool rotated>
static inline void appendFace(TireFacePacket *packet, TStripBuilder *builder) {
    TireOwner &tire = packet->model->tire;
    int wheel = tire.wheel;
    int odd = wheel & 1;
    int mirrored = tire.layout->mirrored(wheel);
    int reverseU = odd != 0;
    int flip = mirrored ? (reverseU ^ 1) != 0 : reverseU != 0;
    builder->endStrip();
    for (int i = 0; i < 4; ++i) {
        float uv[2];
        if (rotated)
            uv[1] = flip ? tireFaceCorners[i][2] * 0.5f + 0.5f : 0.5f - tireFaceCorners[i][2] * 0.5f;
        else
            uv[0] = flip ? 0.5f - tireFaceCorners[i][2] * 0.5f : tireFaceCorners[i][2] * 0.5f + 0.5f;
        uv[rotated ? 0 : 1] = 0.5f - tireFaceCorners[i][1] * 0.5f;
        builder->addVertex(0, tireDetailNormal, uv, 0);
    }
    builder->endStrip();
}

void appendTireFace(TireFacePacket *packet, TStripBuilder *builder) {
    appendFace<false>(packet, builder);
}

void appendRotatedTireFace(TireFacePacket *packet, TStripBuilder *builder) {
    appendFace<true>(packet, builder);
}

void TireDetailPacket::appendInner(TStripBuilder *builder) {
    TireModelState *model = this->model;
    float scale = model->faceRadius / model->base.tire.outerRadius;
    float offset = (model->faceOffset + model->base.tire.width * 0.5f - 0.001f) / model->base.tire.outerRadius;
    builder->endStrip();
    for (int i = 0; i < 4; ++i) {
        float vertex[3], uv[2];
        vertex[0] = offset;
        vertex[1] = tireFaceCorners[i][1] * scale;
        vertex[2] = tireFaceCorners[i][2] * scale;
        unsigned color = 0x80808080;
        uv[0] = tireFaceCorners[i][2] * 0.5f + 0.5f;
        uv[1] = 0.5f - tireFaceCorners[i][1] * 0.5f;
        builder->addVertex(vertex, 0, uv, &color);
    }
    builder->endStrip();
}

RaceTirePacket::Callback::Callback() : detail(0) {}

RaceTirePacket::Callback::~Callback() {}

int RaceTirePacket::Callback::select(int) {
    return 0;
}

int RaceTirePacket::Callback::chooseLevel(float) {
    return detail;
}
