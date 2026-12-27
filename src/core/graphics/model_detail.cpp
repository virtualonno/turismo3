#include "ps2_hw.h"
#include "core/graphics/model_commands.h"
#include "core/graphics/model_resource.h"
#include "core/graphics/model_render.h"
#include "core/graphics/packed_point.h"
#include "core/graphics/pgl.h"
#include "core/graphics/pgl_matrix.h"
#include "core/graphics/pgl_vu.h"
#include "core/graphics/vram.h"


namespace ModelSet {

Callback *renderMode = 0;
int drawFlags = 0;
int setupEnabled = 1;
float detailThreshold = 200.0f;
int useDetailLevels = 0;
float boundsThreshold = 400.0f;
int forcedLevel = -1;
float projectionScale __attribute__((section(".sbss"), aligned(8))) = 0.0f;
float shapePosition __attribute__((section(".sbss"), aligned(4))) = 0.0f;

// Bounds come straight from packed model data and need not be aligned.
struct PackedInt { int value; } __attribute__((packed));

static inline float maximum(float a, float b) {
    return ee_max_s(a, b);
}

static inline float bitsToFloat(long bits) {
    float value;
    EE_MTC1_REG(value, bits);
    return value;
}

} // namespace ModelSet

int drawnStripCount = 0;

// Embedded addresses are relative to the file's former base. Null entries stay null.
#define REBASE(type, ptr) do { (ptr) = (type)((char *)(ptr) + delta); } while (0)

void ModelResource::fixup() {
    int delta = (char *)this - (char *)base;
    if (!delta) return;
    base = this;
    if (passes) {
        REBASE(char **, passes);
        for (int i = 0; i < passCount; ++i)
            if (passes[i]) REBASE(char *, passes[i]);
    }
    if (packets) {
        REBASE(ModelPacket **, packets);
        for (int i = 0; i < packetCount; ++i) {
            if (packets[i]) {
                REBASE(ModelPacket *, packets[i]);
                packets[i]->fixup();
            }
        }
    }
    if (materials) {
        REBASE(ModelMaterial *, materials);
        for (int i = 0; i < materialCount; ++i)
            if (materials[i].data) REBASE(char *, materials[i].data);
    }
    if (textures) {
        REBASE(TexSlot **, textures);
        for (int i = 0; i < textureCount; ++i) {
            if (textures[i]) {
                REBASE(TexSlot *, textures[i]);
                relocateTexture(textures[i]);
            }
        }
    }
    if (textureVariants) {
        REBASE(TexSlot ***, textureVariants);
        for (int i = 0; i < textureVariantCount; ++i) {
            if (textureVariants[i]) {
                REBASE(TexSlot **, textureVariants[i]);
                if (textureVariants[i] != textures) {
                    for (int j = 0; j < textureCount; ++j) {
                        if (textureVariants[i][j]) {
                            REBASE(TexSlot *, textureVariants[i][j]);
                            relocateTexture(textureVariants[i][j]);
                        }
                    }
                }
            }
        }
    }
    if (data) REBASE(char *, data);
    if (variants) {
        REBASE(ModelMaterial **, variants);
        for (int i = 0; i < variantCount; ++i)
            if (variants[i]) REBASE(ModelMaterial *, variants[i]);
    }
    if (tracks) {
        REBASE(ModelTracks::TrackList *, tracks);
        tracks->rebase(delta);
    }
}

#undef REBASE

void ModelResource::prepare() {
    int i;
    if (!this) return;
    for (i = 0; i < textureCount; ++i)
        if (textures[i]) initializeModelChannels(textures[i]);
    if (textureVariants) {
        for (i = 0; i < textureVariantCount; ++i) {
            if (textureVariants[i] && textureVariants[i] != textures) {
                for (int j = 0; j < textureCount; ++j)
                    initializeModelChannels(textureVariants[i][j]);
            }
        }
    }
    if (tracks) tracks->reset();
}

void ModelResource::advance(int id, float step) {
    int i;
    if (!this) return;
    for (i = 0; i < textureCount; ++i)
        if (textures[i]) updateModelChannels(textures[i], step, id);
    if (textureVariants) {
        for (i = 0; i < textureVariantCount; ++i) {
            if (textureVariants[i] && textureVariants[i] != textures) {
                for (int j = 0; j < textureCount; ++j)
                    updateModelChannels(textureVariants[i][j], step, id);
            }
        }
    }
    if (tracks && id < 0) tracks->advance(step);
}

void ModelResource::prepareTextures() {
    int i;
    if (!this) return;
    for (i = 0; i < textureCount; ++i)
        if (textures[i]) updateModelPaletteBlends((unsigned)textures[i]);
    if (textureVariants) {
        for (i = 0; i < textureVariantCount; ++i) {
            if (textureVariants[i] && textureVariants[i] != textures) {
                for (int j = 0; j < textureCount; ++j)
                    updateModelPaletteBlends((unsigned)textureVariants[i][j]);
            }
        }
    }
}

void ModelResource::decrementChannels(int id) {
    int i;
    if (!this) return;
    for (i = 0; i < textureCount; ++i)
        if (textures[i]) decrementModelChannels(textures[i], id);
    if (textureVariants) {
        for (i = 0; i < textureVariantCount; ++i) {
            if (textureVariants[i] && textureVariants[i] != textures) {
                for (int j = 0; j < textureCount; ++j)
                    decrementModelChannels(textureVariants[i][j], id);
            }
        }
    }
}

namespace ModelSet {

float projectedDepth(const void *position) {
    const PackedPoint &point = *(const PackedPoint *)position;
    long xy, z;
    VU_WAIT();
    EE_LDL_LDR_MEM(xy, point);
    EE_LWL_LWR_MEM_HI(z, point);
    EE_PCPYLD_INPLACE(z, xy);
    VU0_QMTC2_NI(z, 1);
    pgluSyncMatrix();
    VU_TRANSFORM(1, 24, 25, 26, 27, 1, 0);
    unsigned long result;
    VU0_QMFC2_NI(result, 1);
    PCPYUD(result, result, result);
    return maximum(bitsToFloat(result >> 32), 0.0001f);
}

float projectedRadius(const Bounds *bounds) {
    float depth = projectedDepth(bounds);
    float radius = bitsToFloat(((const PackedInt *)&bounds->radius)->value);
    return projectionScale * radius / depth;
}

int detailLevel(float size) {
    if (size > detailThreshold) return 0;
    if (size > detailThreshold * 0.5f) return 1;
    if (size > detailThreshold * 0.25f) return 2;
    return 3;
}

int boundsLevel(const Bounds *bounds) {
    float depth = projectedDepth(bounds);
    float size = projectionScale * bounds->radius / depth;
    if (size > boundsThreshold) return 0;
    if (size > boundsThreshold * 0.5f) return 1;
    if (size > boundsThreshold * 0.25f) return 2;
    return 3;
}

} // namespace ModelSet

void ModelResource::beginDraw() {
    if (ModelSet::setupEnabled) pglEnable(5);
    else pglDisable(5);
    pglEnable(4);
    pglDisable(3);
    pglEnable(15);
    pglAlphaFunc(68, 0.0f);
    setModelDepthOffset(0.0f);
    pglDepthMask(1);
    setHudWriteMask(~0u);
    setHudBlend(3);
    setModelBlendFactors(6, 32);
    setModelAlphaMode(5, 0.5f);
    setModelBlendMode(0);
    setPglMaterialTable((unsigned)materials);
    pgluSetStripMode((int)applyStripState);
}

void ModelResource::endDraw() {
    pglEnable(17);
    pglDisable(4);
    pglDisable(3);
    pglDepthMask(1);
    setHudWriteMask(~0u);
}

void drawAllModelPasses(ModelResource *model) {
    if (model) {
        model->beginDraw();
        for (int i = 0; i < model->passCount; ++i)
            model->drawParts(i);
        model->endDraw();
    }
}

void ModelResource::draw(int mode) {
    beginDraw();
    drawParts(mode);
    endDraw();
}

/* Loads a corner, which need not be aligned, into vf1. */
#define LOAD_CORNER(corner) do { \
        const ModelSet::PackedPoint &point_ = *(const ModelSet::PackedPoint *)(corner); \
        long xy_, z_; \
        EE_LDL_LDR_MEM(xy_, point_); \
        EE_LWL_LWR_MEM_HI(z_, point_); \
        EE_PCPYLD_INPLACE(z_, xy_); \
        VU0_QMTC2_NI(z_, 1); \
    } while (0)

/* Negative w swaps each pair of opposite planes in the clip flags. */
#define SWAP_PLANES(flags) (((flags) >> 1 | 0x2a) ^ ((flags) << 1 | 0x15))

/* Runs one pass of the model: a list of byte commands ended by a zero. */
void ModelResource::drawParts(int part) {
    if (!this || part >= passCount) return;
    const unsigned char *data = (const unsigned char *)passes[part];
    if (!data) return;

    int level = -1;
    if (ModelSet::useDetailLevels) {
        if (textureVariants && ModelSet::forcedLevel < 0)
            level = ModelSet::boundsLevel((const ModelSet::Bounds *)this->data + part);
        else
            level = ModelSet::forcedLevel;
        if (level >= textureVariantCount) level = textureVariantCount - 1;
    }

    int color = pglGetRGB();
    int command, index;
    while ((command = *data++) != 0) {
        switch (command) {
        case 2:
            draw(*data++);
            break;
        case 3: {
            int pass = NEXT_INDEX(data);
            draw(pass);
            break;
        }
        case 4:
            pgluCallTstrip((PglDisplayList *)packets[*data++]);
            ++drawnStripCount;
            break;
        case 5: {
            int packet = NEXT_INDEX(data);
            pgluCallTstrip((PglDisplayList *)packets[packet]);
            ++drawnStripCount;
            break;
        }
        case 53: {
            /* Blends between consecutive packets of an animated shape. */
            int packet = NEXT_INDEX(data);
            int count = NEXT_INDEX(data);
            float position = ModelSet::shapePosition * count;
            int frame = (int)position;
            if (frame >= count) frame = count - 1;
            pglProjectionScale(position - frame);
            pgluCallTstrip((PglDisplayList *)packets[packet + frame]);
            ++drawnStripCount;
            break;
        }
        case 52: {
            float value = READ_FLOAT(data);
            data += 4;
            ModelSet::setShapePosition(value);
            break;
        }
        case 10: {
            /* Skips ahead if the corners all lie outside one clip plane. */
            int corners = *data++;
            int outside = 0x3f;
            int clipped = 0;
            pgluLoadClipMatrix();
            VU_WAIT();
            for (int i = 0; i < corners; ++i) {
                int clip[4] __attribute__((aligned(16)));
                int guard[4] __attribute__((aligned(16)));
                LOAD_CORNER(data);
                data += sizeof(ModelSet::PackedPoint);
                VU_TRANSFORM(1, 24, 25, 26, 27, 1, 0);
                VU0_VMUL_XYZW(2, 1, 20);
                VU0_VCLIPW_XYZ(1);
                VU_STORE(1, clip);
                VU0_VCLIPW_XYZ(2);
                VU_STORE(2, guard);
                vu0_vnop_nop();
                VU_WAIT();
                int clipW = clip[3];
                VU_WAIT();
                int guardW = guard[3];
                VU_WAIT();
                int flags = (int)vu0_cfc2_clip();
                int planes = flags >> 6;
                if (clipW < 0) planes = SWAP_PLANES(planes);
                outside &= planes;
                if (guardW < 0) flags = SWAP_PLANES(flags);
                flags &= 0x3f;
                clipped |= flags;
            }
            if (outside || (ModelSet::drawFlags && (clipped & 0x10))) {
                JUMP(data, READ_SHORT(data));
            } else {
                data += 2;
                if (!clipped) pglDisable(17);
                else pglEnable(17);
            }
            break;
        }
        case 11:
            pglEnable(17);
            break;
        case 43:
            index = *data++;
            goto bindTexture;
        case 44:
            index = NEXT_INDEX(data);
        bindTexture: {
            TexSlot *texture = 0;
            if (textureVariants && level >= 0) texture = textureVariants[level][index];
            else if (textures) texture = textures[index];
            if (texture) {
                gVramPool.uploadTexTable((TexTable *)texture);
                setPglTextureTable((unsigned)((TexTable *)texture)->entries);
            }
            break;
        }
        case 33: {
            int fog = READ_INT(data);
            data += 4;
            pglFogColor(fog);
            break;
        }
        case 34:
            color = pglGetRGB();
            break;
        case 35:
            pglFogColor(color);
            break;
        default:
            data = ModelSet::runCommand(command, data);
            break;
        }
    }
}

namespace ModelSet {

/* Runs a command that draws nothing itself and returns the next one. */
const unsigned char *runCommand(unsigned char command, const unsigned char *data) {
    switch (command) {
    case 1:
        break;
    case 8:
        JUMP(data, *(const signed char *)data);
        break;
    case 9:
        JUMP(data, READ_SHORT(data));
        break;
    case 6: {
        int index = READ_SHORT(data);
        data += 2;
        unsigned count = *data++;
        unsigned choice = renderMode ? renderMode->select(index) : 0;
        if (choice >= count) {
            data += count * 2;
        } else {
            choice *= 2;
            data += choice;
            JUMP(data, READ_SHORT(data));
        }
        break;
    }
    case 7: {
        float size = projectedRadius((const Bounds *)data);
        int level = renderMode ? renderMode->chooseLevel(size) : detailLevel(size);
        data += sizeof(Bounds);
        int count = *data++;
        if (level >= count) level = count - 1;
        data += level * 2;
        JUMP(data, READ_SHORT(data));
        break;
    }
    case 12:
        pglPushMatrix();
        break;
    case 13:
        pglPopMatrix();
        break;
    case 14:
        pglMatrixMode(*data++);
        break;
    case 15:
        pglLoadMatrix((const float *)data);
        data += 64;
        break;
    case 16:
        pglMultiplyMatrix((const float *)data);
        data += 64;
        break;
    case 17: {
        float x = READ_FLOAT(data);
        data += 4;
        float y = READ_FLOAT(data);
        data += 4;
        float z = READ_FLOAT(data);
        data += 4;
        translateModel(x, y, z);
        break;
    }
    case 18: {
        float x = READ_FLOAT(data);
        data += 4;
        float y = READ_FLOAT(data);
        data += 4;
        float z = READ_FLOAT(data);
        data += 4;
        scaleModel(x, y, z);
        break;
    }
    case 19: {
        float degrees = READ_FLOAT(data);
        data += 4;
        float x = READ_FLOAT(data);
        data += 4;
        float y = READ_FLOAT(data);
        data += 4;
        float z = READ_FLOAT(data);
        data += 4;
        pglRotate(degrees, x, y, z);
        break;
    }
    case 20: {
        float value = READ_FLOAT(data);
        data += 4;
        pglRotateX(value);
        break;
    }
    case 21: {
        float value = READ_FLOAT(data);
        data += 4;
        gt2k_menu::setCameraParamFloat(value);
        break;
    }
    case 22: {
        float value = READ_FLOAT(data);
        data += 4;
        pglRotateZ(value);
        break;
    }
    case 23:
        if (setupEnabled) pglEnable(5);
        break;
    case 24:
        pglDisable(5);
        break;
    case 25:
        setHudBlend(*data++);
        break;
    case 26:
        pglEnable(4);
        break;
    case 27:
        pglDisable(4);
        break;
    case 28: {
        int func = *data++;
        int reference = *data++;
        setModelBlendFactors(func, reference);
        break;
    }
    case 29:
        pglEnable(3);
        break;
    case 30:
        pglDisable(3);
        break;
    case 31:
        setModelAlphaMode(*data++, 0.5f);
        break;
    case 32: {
        int func = *data++;
        int alpha = *data++;
        pglBlendFixed(func, alpha);
        break;
    }
    case 36: {
        unsigned mask = ~READ_INT(data);
        data += 4;
        setHudWriteMask(mask);
        break;
    }
    case 37:
        pglDepthMask(0);
        break;
    case 38:
        pglDepthMask(1);
        break;
    case 39: {
        float value = READ_FLOAT(data);
        data += 4;
        setModelDepthOffset(value);
        break;
    }
    case 40: {
        float a = READ_FLOAT(data);
        data += 4;
        float b = READ_FLOAT(data);
        data += 4;
        float c = READ_FLOAT(data);
        data += 4;
        float d = READ_FLOAT(data);
        data += 4;
        setModelPointDepthOffset(a, b, c, d);
        break;
    }
    case 41:
        selectAlternateTexture(*data++);
        break;
    case 42:
        selectAlternateMaterial(*data++);
        break;
    case 45:
        pglEnable(15);
        break;
    case 46:
        pglDisable(15);
        break;
    case 47:
        setModelBlendMode(*data++);
        break;
    case 49: {
        float x = READ_FLOAT(data);
        data += 4;
        float y = READ_FLOAT(data);
        data += 4;
        float z = READ_FLOAT(data);
        data += 4;
        setReflectionTarget(x, y, z);
        break;
    }
    case 50: {
        float value = READ_FLOAT(data);
        data += 4;
        setModelFactor(3, value);
        break;
    }
    case 51: {
        float bias[4];
        bias[0] = READ_FLOAT(data);
        data += 4;
        bias[1] = READ_FLOAT(data);
        data += 4;
        bias[2] = READ_FLOAT(data);
        data += 4;
        bias[3] = READ_FLOAT(data);
        data += 4;
        pglSetModelScale(3, bias);
        break;
    }
    case 54: {
        float value = READ_FLOAT(data);
        data += 4;
        setModelFactor(2, value);
        break;
    }
    case 55: {
        float scale[4];
        scale[0] = READ_FLOAT(data);
        data += 4;
        scale[1] = READ_FLOAT(data);
        data += 4;
        scale[2] = READ_FLOAT(data);
        data += 4;
        scale[3] = READ_FLOAT(data);
        data += 4;
        pglSetModelScale(2, scale);
        break;
    }
    }
    return data;
}

} // namespace ModelSet

extern "C" void selectTextureVariant(ModelResource *model, int variant) {
    if (!model || !model->textures) return;
    for (int i = 0; i < model->textureCount; ++i) {
        TexSlot *slot = model->textures[i];
        if (slot) changeTextureVariant(slot, variant);
    }
}

namespace ModelSet {

struct Model {
    unsigned char header[26];
    unsigned short variantCount;
    unsigned char reserved[12];
    void *active;
    unsigned char padding[12];
    void **variants;
};

void selectVariant(Model *model, int index) {
    if (model && index < model->variantCount) model->active = model->variants[index];
}

void setFirstBinding(unsigned int binding) {
    setPglAlternateMaterials(binding);
}

void setSecondBinding(unsigned int binding) {
    setPglAlternateTextures(binding);
}

void setRenderMode(int mode) {
    renderMode = reinterpret_cast<Callback *>(mode);
}

/* Chooses the packets an animated shape is blended from: 0 is its first, 1 its last. */
void setShapePosition(float position) {
    if (position < 0.0f) position = 0.0f;
    if (position > 1.0f) position = 1.0f;
    shapePosition = position;
}

void setDrawFlags(int flags) {
    drawFlags = flags;
}

void setDetailThreshold(float size) {
    detailThreshold = size;
}

void setSetupEnabled(int enabled) {
    setupEnabled = enabled;
}

void setDetailEnabled(int enabled) {
    useDetailLevels = enabled;
}

void setBoundsThreshold(float size) {
    boundsThreshold = size;
}

void forceLevel(int level) {
    forcedLevel = level;
}

// Maps a projected point to the screen, with the viewport in vf22 and vf23.
#define TO_VIEWPORT(v) VU0_TO_VIEWPORT_VF(v)

// Reads how far apart two vectors are in x.
#define READ_DISTANCE(out, a, b) do { \
        long a_, b_; \
        VU0_QMFC2_NI(a_, a); \
        VU0_QMFC2_NI(b_, b); \
        float from_ = bitsToFloat(a_); \
        float to_ = bitsToFloat(b_); \
        (out) = __builtin_fabsf(to_ - from_); \
    } while (0)

// Keeps the pixels one unit spans at unit distance from the eye, times scale.
void setProjectionScale(float scale) {
    VU_WAIT();
    VU0_VMOVE_XYZW(1, 0);
    VU0_VMOVE_XYZW(2, 0);
    VU0_VSUBW_Z(1, 1, 0);
    VU0_VSUBW_XZ(2, 2, 0);
    pgluLoadProjectionMatrix();
    VU_TRANSFORM(1, 20, 21, 22, 23, 1, 1);
    VU_TRANSFORM(2, 20, 21, 22, 23, 2, 2);
    pgluLoadViewport();
    TO_VIEWPORT(1);
    TO_VIEWPORT(2);
    float width;
    READ_DISTANCE(width, 1, 2);
    projectionScale = width * scale;
}

Callback::~Callback() {}

int Callback::select(int) {
    return 0;
}

int Callback::chooseLevel(float size) {
    return detailLevel(size);
}

} // namespace ModelSet
