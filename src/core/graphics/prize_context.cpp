#include "core/graphics/prize_model.h"
#include "core/graphics/model_resource.h"
#include "core/graphics/pgl.h"
#include "core/graphics/pgl_matrix.h"
#include "core/hud/hud_texture.h"
#include "core/system/video_mode.h"

extern "C" void pglLightParameter(int light, int property, const float *value);
extern "C" void pglSetAmbient(int parameter, const float *value);

PrizeMatrix &PrizeMatrix::operator=(const PrizeMatrix &source) {
    float *out = data;
    const float *in = source.data;
    for (int i = 15; i >= 0; --i)
        *out++ = *in++;
    return *this;
}

extern "C" void applyPrizeLight(const float *params, int light) {
    pglLightParameter(light, 13, params);
    pglLightParameter(light, 1, params + 4);
    pglLightParameter(light, 0, params + 8);
    pglLightParameter(light, 4, params + 12);
    pglEnable(light);
}

int PrizeMatrix::apply(float height, int vertical) {
    float *matrix = allocateHudVertices(4);
    // Project along the light direction onto the horizontal plane at this height.
    if (data[1] == 0.0f) return 0;
    float x, z;
    if (vertical || (data[1] < 0.0001f && data[1] > -0.0001f)) {
        x = z = 0.0f;
    } else {
        x = -data[0] / data[1];
        z = -data[2] / data[1];
    }
    matrix[0] = 1.0f;
    matrix[4] = x;
    matrix[8] = 0.0f;
    matrix[12] = 0.0f;
    matrix[1] = 0.0f;
    matrix[5] = 0.0f;
    matrix[9] = 0.0f;
    matrix[13] = height;
    matrix[2] = 0.0f;
    matrix[6] = z;
    matrix[10] = 1.0f;
    matrix[14] = 0.0f;
    matrix[3] = 0.0f;
    matrix[7] = 0.0f;
    matrix[11] = 0.0f;
    matrix[15] = 1.0f;
    pglMultiplyMatrix(matrix);
    return 1;
}

static inline void applyMatrix(const PrizeModelSetContext *context, int index) {
    float *matrix = allocateHudVertices(4);
    float *out = matrix;
    const float *source = index ? context->second.data : context->first.data;
    for (int i = 15; i >= 0; --i)
        *out++ = *source++;
    pglMultiplyMatrix(matrix);
}

void PrizeModelSetContext::applyFirst() {
    applyMatrix(this, 0);
}

void PrizeModelSetContext::applySecond() {
    applyMatrix(this, 1);
}

void PrizeModelSetContext::copy(const PrizeModelSetContext &source) {
    frame = source.frame;
    first = source.first;
    second = source.second;
}

void PrizeMatrix::blend(float wa, const PrizeMatrix &a, float wb, const PrizeMatrix &b) {
    float *out = data;
    const float *left = a.data;
    const float *right = b.data;
    for (int i = 15; i >= 0; --i)
        *out++ = wa * *left++ + wb * *right++;
}

void PrizeModel::fixup() {
    int offset = (char *)this - (char *)base;
    if (offset) {
        base = this;
        if (resource) {
            resource = (ModelResource *)((char *)resource + offset);
            resource->fixup();
        }
        if (firstTable)
            firstTable = (PrizeMatrix *)((char *)firstTable + offset);
        if (secondTable)
            secondTable = (PrizeMatrix *)((char *)secondTable + offset);
        if (matrices)
            matrices = (PrizeMatrix *)((char *)matrices + offset);
#if GT3_PRIZE_MATRIX_BLEND
        frameRate /= VideoFrameRate;
#else
        frameRate = 60.0f / frameRate;
#endif
    }
}

// Japan's sampler has its blend built in; the other releases pass it in.
static inline void samplePose(PrizeModel *model, PrizeModelSetContext *context) {
#if GT3_PRIZE_MATRIX_BLEND
    model->sample(context, blendPrizeTransform);
#else
    model->sample(context);
#endif
}

void PrizeModel::advance(PrizeModelSetContext *context) {
    int wraps = 0;
    context->frame += frameRate;
    while (context->frame >= lastFrame + 1.0f) {
        float over = context->frame - (lastFrame + 1.0f);
        if (over >= 0.0) context->frame = currentFrame + over;
        if (++wraps > 20) {
            context->frame = lastFrame;
            break;
        }
    }
    samplePose(this, context);
}

void PrizeModel::present(PrizeModelSetContext *context) {
    context->frame = currentFrame;
    samplePose(this, context);
}

// The Japanese release always blends linearly; later releases let the caller
// choose the blend.
#if GT3_PRIZE_MATRIX_BLEND
#define BLEND_MATRICES(out, wa, a, wb, b) blend(&(out), wa, a, wb, b)
void PrizeModel::sample(PrizeModelSetContext *context, PrizeBlend blend)
#else
#define BLEND_MATRICES(out, wa, a, wb, b) (out).blend(wa, a, wb, b)
void PrizeModel::sample(PrizeModelSetContext *context)
#endif
{
    int frame = (int)context->frame;
    float right = context->frame - frame;
    float left = frame + 1 - context->frame;
    int next = frame == (int)lastFrame ? (int)currentFrame : frame + 1;
    if (firstTable) {
        if (constantTables & 1) {
            context->first = firstTable[0];
        } else {
            BLEND_MATRICES(context->first, left, firstTable[frame], right, firstTable[next]);
        }
    }
    if (secondTable) {
        if (constantTables & 2) {
            context->second = secondTable[0];
        } else {
            BLEND_MATRICES(context->second, left, secondTable[frame], right, secondTable[next]);
        }
    }
}

void PrizeModel::reset(PrizeModelSetContext *context) {
    context->frame = firstFrame;
    context->first.setDiagonal(1.0f);
    context->second.setDiagonal(1.0f);
}

int PrizeModel::applyMatrix(int index, float height, int vertical) {
    if (index >= matrixCount)
        return 0;
    return matrices[index].apply(height, vertical);
}

void configurePrizeLights(PrizeModel *model) {
    static const float prizeAmbient[4] __attribute__((aligned(16))) = { 0.0f, 0.0f, 0.0f, 1.0f };
    static const int prizeLightSlots[8] = {
        PGL_LIGHT0, PGL_LIGHT0 + 1, PGL_LIGHT0 + 2, PGL_LIGHT0 + 3,
        PGL_LIGHT0 + 4, PGL_LIGHT0 + 5, PGL_LIGHT0 + 6, PGL_LIGHT0 + 7
    };
    pglResetLighting();
    pglSetAmbient(PGL_GLOBAL_AMBIENT, prizeAmbient);
    for (int i = 0; i < 8; ++i) {
        if (i < model->matrixCount)
            applyPrizeLight(model->matrices[i].data, prizeLightSlots[i]);
        else
            pglDisable(prizeLightSlots[i]);
    }
}
