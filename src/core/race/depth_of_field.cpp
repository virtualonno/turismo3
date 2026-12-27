#include "core/race/depth_of_field.h"
#include "core/graphics/ee_math.h"
#include "core/graphics/pgl.h"
#include "core/graphics/pgl_matrix.h"
#include "core/graphics/pgl_state.h"
#include "core/graphics/surface.h"
#include "core/graphics/vram.h"
#include "core/system/video_mode.h"

extern "C" {
void pglSetVertexDepth(float depth);
void pglTexRecti(int x0, int y0, int x1, int y1, int srcU0, int srcV0, int srcU1, int srcV1);
void pglTexRectf(float x0, float y0, float x1, float y1, float srcU0, float srcV0, float srcU1, float srcV1);
void setHudBlend(int func);
void setHudFade(int depth, int alpha);
}

namespace pdistd {
float expf(float);
float logf(float);
}

struct BlurLevel {
    int x, y, width, height;
};

// The work surface holds each level at half the size of the one before it.
extern const BlurLevel blurLevels[5] = {
    { 0, 0, 320, VideoHeight / 2 },
    { 320, 0, 320, VideoHeight / 4 },
    { 320, VideoHeight / 4, 160, VideoHeight / 4 },
    { 480, VideoHeight / 4, 160, VideoHeight / 8 },
    { 480, VideoHeight * 3 / 8, 160, VideoHeight / 8 },
};

float depthOfFieldSetFocalLength(unsigned int lens, float millimeters, float aspect);
void copyFocusBuffer(DepthOfField *, Surface *target);
void resetFocusDepth(DepthOfField *, Surface *depth);
void buildBlurLevels(DepthOfField *field, Surface *source);
void drawBlurLevel(DepthOfField *field, int level, float alpha);

DepthOfField::DepthOfField() {
    depthOfFieldSetFocalLength(reinterpret_cast<unsigned int>(this), 35.0f, 1.333f);
    fNumber = 2.0f;
    sensorWidth = 0.035f;
    focusDistance = 10.0f;
    maxFrontBlur = 8.0f;
    maxBackBlur = 4.0f;
    frontSteps = 2;
    backSteps = 1;
    nearPlane = 0.1f;
    farPlane = 1000.0f;
}

float depthOfFieldSetFocalLength(unsigned int lens, float millimeters, float aspect) {
    DepthOfField *field = reinterpret_cast<DepthOfField *>(lens);
    field->focalLength = millimeters;
    field->focalScale = EeMath::rsqrt(millimeters * 0.001f, aspect * aspect + 1.0f);
    return field->focalScale;
}

void DepthOfField::updateProjection() {
    float matrix[16];
    pglMatrixMode(1);
    pglStoreMatrix(matrix);
    pglMatrixMode(0);
    nearPlane = matrix[14] / (matrix[10] + 1.0f);
    farPlane = matrix[14] / (matrix[10] - 1.0f);
    sensorWidth = focalScale * 0.5f * matrix[5];
}

void composeDepthOfField(DepthOfField *field, Surface *target, Surface *source, Surface *depth, Surface *work) {
    field->workSurface = *work;
    buildBlurLevels(field, source);
    target->bindDraw();
    depth->bindDepth();
    pglEnable(5);
    setHudBlend(3);
    pglDepthMask(0);
    pglDisable(8);
    pglEnable(6);
    pglAlphaFunc(68, 1.0f);

    float width2 = field->sensorWidth * field->sensorWidth;
    float pitch = field->focalScale / source->height;
    float span = field->focusDistance - field->sensorWidth;
    float a = (field->nearPlane + field->farPlane) / (field->nearPlane - field->farPlane);
    float b = field->nearPlane * field->farPlane * -2.0f / (field->nearPlane - field->farPlane);
    int i;
    for (i = 0; ; ++i) {
        float radius = pdistd::expf(i * 0.6931472f / field->frontSteps);
        if (radius > field->maxFrontBlur) break;
        int step = (i + 1) % field->frontSteps;
        float alpha;
        if (step == 0) alpha = 1.0f;
        else alpha = float(step) / field->frontSteps;
        float z = width2 * field->focusDistance / (width2 - span * radius * pitch * field->fNumber);
        if (z > field->nearPlane || z < 0.0f) break;
        pglSetVertexDepth(z);
        drawBlurLevel(field, i / field->frontSteps, alpha);
    }
    resetFocusDepth(field, depth);
    target->bindDraw();
    depth->bindDepth();
    pglEnable(5);
    pglEnable(6);
    pglAlphaFunc(68, 1.0f);
    for (i = 0; ; ++i) {
        float radius = pdistd::expf(i * 0.6931472f / field->backSteps);
        if (radius > field->maxBackBlur) break;
        int step = (i + 1) % field->backSteps;
        float alpha;
        if (step == 0) alpha = 1.0f;
        else alpha = float(step) / field->backSteps;
        float z = width2 * field->focusDistance / (width2 + span * radius * pitch * field->fNumber);
        if (z < field->farPlane) break;
        setHudFade(0xffffff - int((1.0f - (a * z + b) / z) * 8388608.0f), 255);
        drawBlurLevel(field, i / field->backSteps, alpha);
    }
    resetFocusDepth(field, depth);
    pglDepthMask(1);
    pglEnable(5);
    pglDisable(6);
}

void renderDepthOfField(DepthOfField *field, Surface *target, Surface *source, float blend, int mode) {
    Surface focus(gGraphicsMemory.fieldDepth, 49);
    copyFocusBuffer(field, &focus);
    pglDisable(PGL_DEPTH_TEST);
    target->deflickerFrom(source, mode, blend);
    int base = gGraphicsMemory.depth.front().base;
    if (base == target->base) base += 320 * VideoHeight;
    Surface *work = &field->workSurface;
    work->setBase(base);
    work->setSize(320, VideoHeight / 2);
    composeDepthOfField(field, target, source, &focus, work);
}

void blendDepthOfField(DepthOfField *field, Surface *target, Surface *source, Surface *depth,
                       Surface *work, float weight, int singlePass) {
    field->workSurface = *work;
    buildBlurLevels(field, source);
    target->bindDraw();
    depth->bindDepth();
    pglEnable(5);
    setHudBlend(3);
    pglDepthMask(0);
    pglDisable(8);
    pglEnable(6);
    pglAlphaFunc(68, 1.0f);

    float width2 = field->sensorWidth * field->sensorWidth;
    float pitch = field->focalScale / source->height;
    float span = field->focusDistance - field->sensorWidth;
    float previous = 0.0f;
    int i;
    for (i = field->backSteps * int(pdistd::logf(field->maxBackBlur + 1.0f) / 0.6931472f); i >= 0; --i) {
        float radius = pdistd::expf(i * 0.6931472f / field->backSteps);
        float alpha = float(field->backSteps - i % field->backSteps) / field->backSteps;
        float z = width2 * field->focusDistance / (width2 + span * radius * pitch * field->fNumber);
        if (z < field->farPlane) continue;
        pglSetVertexDepth(previous);
        drawBlurLevel(field, i / field->backSteps, alpha);
        previous = z;
    }
    pglDisable(6);
    pglSetVertexDepth(previous);
    target->deflickerFrom(source, singlePass, weight);
    target->bindDraw();
    depth->bindDepth();
    pglDepthMask(0);
    pglEnable(5);
    pglEnable(6);
    pglAlphaFunc(68, 1.0f);
    for (i = 0; ; ++i) {
        float radius = pdistd::expf(i * 0.6931472f / field->frontSteps);
        if (radius > field->maxFrontBlur) break;
        int step = (i + 1) % field->frontSteps;
        float alpha;
        if (step == 0) alpha = 1.0f;
        else alpha = float(step) / field->frontSteps;
        float z = width2 * field->focusDistance / (width2 - span * radius * pitch * field->fNumber);
        if (z > field->nearPlane || z < 0.0f) break;
        pglSetVertexDepth(z);
        drawBlurLevel(field, i / field->frontSteps, alpha);
    }
    pglDepthMask(1);
    pglEnable(5);
    pglDisable(6);
}

void copyFocusBuffer(DepthOfField *, Surface *target) {
    gGraphicsMemory.depth.front().bindTexture();
    target->bindDraw();
    pglTexParameter(3, 0);
    pglTexParameter(2, 0);
    pglDisable(4);
    pglDisable(6);
    pglDisable(5);
    pglSetVertexDepth(0.0f);
    pglColor4f(1.0f, 1.0f, 1.0f, 1.0f);
    pglTexRecti(0, 0, 640, VideoHeight, 0, 0, 640, VideoHeight);
}

void resetFocusDepth(DepthOfField *, Surface *depth) {
    depth->setFormat(1);
    depth->bindDraw();
    pglDisable(5);
    pglEnable(6);
    pglAlphaFunc(164, 1.0f);
    pglColor4f(1.0f, 1.0f, 1.0f, 1.0f);
    pglFillStrip(0, 0, 640, VideoHeight);
    depth->setFormat(49);
}

// Halve the source repeatedly into the levels of the work surface.
void buildBlurLevels(DepthOfField *field, Surface *source) {
    Surface *work = &field->workSurface;
    work->setFormat(1);
    work->setFieldMode(0);
    work->setState(0);
    int x = 0, y = 0;
    int width = (source->width + 63) & ~63, height = source->height;
    pglDisable(4);
    pglDisable(6);
    pglDisable(5);
    work->bindDraw();
    source->bindTexture();
    pglTexParameter(3, 1);
    pglTexParameter(2, 1);
    for (int i = 0; i < 5; ++i) {
        if (i == 1) work->bindTexture();
        int left = x, top = y, lastWidth = width, lastHeight = height;
        x = blurLevels[i].x, y = blurLevels[i].y;
        width = blurLevels[i].width, height = blurLevels[i].height;
        pglTexParameter(4, 2);
        pglTexParameter(5, 2);
        int right = left + lastWidth, bottom = top + lastHeight;
        pglTexRegion(0, left, right - 1);
        pglTexRegion(1, top, bottom - 1);
        pglTexParameter(2, 1);
        pglTexRect(x, y, x + width, y + height, left + 0.5f, top + 0.5f, right + 0.5f, bottom + 0.5f);
        pglTexFlush();
    }
}

void drawBlurLevel(DepthOfField *field, int level, float alpha) {
    if (level >= 5) return;
    field->workSurface.bindTexture();
    int x = blurLevels[level].x, y = blurLevels[level].y;
    int width = blurLevels[level].width, height = blurLevels[level].height;
    pglTexParameter(4, 2);
    pglTexParameter(5, 2);
    pglTexRegion(0, x, x + width - 1);
    pglTexRegion(1, y, y + height - 1);
    if (alpha == 1.0f) {
        pglDisable(6);
    } else {
        pglEnable(6);
        pglColor4f(1.0f, 1.0f, 1.0f, alpha);
    }
    float step = width / 10.0f;
    float left = 0.0f, right = 64.0f;
    float u = x - 0.5f, nextU = u + step;
    for (int i = 0; i < 10; ++i) {
        pglTexRectf(left, 0.0f, right, VideoHeight, u, y - 0.5f, nextU, y + height - 0.5f);
        left = right;
        right += 64.0f;
        u = nextU;
        nextU += step;
    }
}
