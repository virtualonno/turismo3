#include "core/graphics/flare.h"
#include "core/graphics/pgl.h"
#include "core/graphics/pgl_buffer.h"
#include "core/graphics/pgl_packet.h"
#include "core/graphics/pgl_project.h"
#include "core/graphics/pgl_state.h"

/* Projects a point to fractional pixels, sets the depth and fog of the vertices
   that follow, and returns the depth in clip space. */
float projectFlareVertex(const SceneVector *point, float *x, float *y) {
    float position[4] __attribute__((aligned(16)));
    int fixed[4] __attribute__((aligned(16)));
    PglState *state = pglContext();
    float lineScale = 16.0f;
    if (state->halfHeight) lineScale = 8.0f;
    pgluLoadClipMatrix();
    LOAD_POINT(point);
    TO_CLIP_SPACE();
    DIVIDE_BY_W();
    STORE_PROJECTED(position);
    float depth = position[2];
    TO_VIEWPORT();
    TO_GS_FIXED();
    STORE_PROJECTED(fixed);
    *x = (fixed[0] - state->drawBuffer.offsetX) * 0.0625f;
    *y = (fixed[1] - state->drawBuffer.offsetY) / lineScale;
    fixed[2] >>= 4;
    fixed[3] >>= 4;
    state->depthFog = (fixed[3] << 24) | fixed[2];
    return depth;
}

/* Approximates a filled circle with five rectangles. */
void fillFlareDisc(float x, float y, float radius, float aspect) {
    int outer = (int)(radius * 0.923879f);
    int middle = (int)(radius * 0.707107f);
    int inner = (int)(radius * 0.382683f);
    int centerX = (int)x, centerY = (int)y;
    int outerY = (int)(outer * aspect);
    int middleY = (int)(middle * aspect);
    int innerY = (int)(inner * aspect);
    pglFillRect(centerX - inner, centerY - outerY, centerX + inner, centerY + outerY);
    pglFillRect(centerX - middle, centerY - middleY, centerX - inner, centerY + middleY);
    pglFillRect(centerX - outer, centerY - innerY, centerX - middle, centerY + innerY);
    pglFillRect(centerX + inner, centerY - middleY, centerX + middle, centerY + middleY);
    pglFillRect(centerX + middle, centerY - innerY, centerX + outer, centerY + innerY);
}

extern "C" void pgluSetTarget(unsigned int base, int width, int height) {
    pglDrawBuffer(base, 0, width, height);
    pglScissor(0, 0, width, height);
    pglField(0);
    pglDrawMode(0);
}

void bindStripTexture(int base, int width, int height) {
    pglTexFlush();
    pglTexImage(0, base, 0, (width + 63) & 0xffffffc0);
    pglTexSize(width, height);
    pglTexRegion(PGL_AXIS_U, 0, width);
    pglTexRegion(PGL_AXIS_V, 0, height);
    pglTexParameter(PGL_WRAP_U, PGL_CLAMP);
    pglTexParameter(PGL_WRAP_V, PGL_CLAMP);
}

void copyStripTarget(ReadbackStrip *strip, int x0, int y0, int x1, int y1) {
    PglState *state = pglContext();
    int width = x1 - x0, height = y1 - y0;
    int targetWidth = strip->targetWidth, targetHeight = strip->targetHeight;
    if (targetWidth < width) width = targetWidth;
    if (targetHeight < height) height = targetHeight;
    if (state->halfHeight) {
        y0 /= 2;
        y1 /= 2;
    }
    pgluSetTarget(strip->targetBase, targetWidth, targetHeight);
    bindStripTexture(strip->sourceBase, strip->sourceWidth, strip->sourceHeight);
    pglDisable(PGL_DEPTH_TEST);
    pglColor4f(1.0f, 1.0f, 1.0f, 1.0f);
    pglTexParameter(PGL_MAG_FILTER, PGL_NEAREST);
    pglTexParameter(PGL_MIN_FILTER, PGL_NEAREST);
    pglTexRecti(0, 0, width, height, x0, y0, x1, y1);
}

/* Halves the target over itself until one pixel remains. */
extern "C" void reduceStripTarget(ReadbackStrip *strip, int width, int height) {
    int targetWidth = strip->targetWidth, targetHeight = strip->targetHeight;
    if (targetWidth < width) width = targetWidth;
    if (targetHeight < height) height = targetHeight;
    pgluSetTarget(strip->targetBase, targetWidth, targetHeight);
    bindStripTexture(strip->targetBase, targetWidth, targetHeight);
    pglColor4f(1.0f, 1.0f, 1.0f, 1.0f);
    pglTexParameter(PGL_MAG_FILTER, PGL_LINEAR);
    pglTexParameter(PGL_MIN_FILTER, PGL_LINEAR);
    while (width >= 2 || height >= 2) {
        int nextWidth = width >> 1, nextHeight = height >> 1;
        // An odd extent only drops its last column or row in this pass.
        if (nextWidth * 2 != width) nextWidth = nextWidth * 2;
        if (nextHeight * 2 != height) nextHeight = nextHeight * 2;
        if (nextWidth <= 0) nextWidth = 1;
        if (nextHeight <= 0) nextHeight = 1;
        pglTexFlush();
        pglTexRectf(0.0f, 0.0f, nextWidth, nextHeight, 0.5f, 0.5f, width + 0.5f, height + 0.5f);
        width = nextWidth;
        height = nextHeight;
    }
}

// Record a square reduction as a callable DMA chain, leaving the frame cursor intact.
void *buildGlarePacket(ReadbackStrip *strip, int step) {
    PglState *state = pglContext();
    int width = strip->targetWidth, height = strip->targetHeight;
    if (width < step) step = width;
    unsigned *saved = state->packet;
    pgluSetTarget(strip->targetBase, width, height);
    bindStripTexture(strip->targetBase, width, height);
    __pglFlushVertices();
    unsigned *start = state->packet;
    pglColor4f(1.0f, 1.0f, 1.0f, 1.0f);
    pglTexParameter(PGL_MAG_FILTER, PGL_LINEAR);
    pglTexParameter(PGL_MIN_FILTER, PGL_LINEAR);
    while (step >= 2) {
        int next = step >> 1;
        if (next * 2 != step) next *= 2;
        pglTexFlush();
        pglTexRectf(0.0f, 0.0f, next, next, 0.5f, 0.5f, step + 0.5f, step + 0.5f);
        step = next;
    }
    unsigned *end = state->packet;
    end[0] = DMA_RET;
    end[1] = 0;
    end[2] = 0;
    end[3] = 0;
    end += 4;
    int words = end - start;
    unsigned *out = (unsigned *)allocateHudVertices(words / 4) + words;
    while (start < end) *--out = *--end;
    state->packet = saved;
    state->dirty |= DIRTY_FRAME | DIRTY_XYOFFSET;
    state->depthValid = 0;
    return out;
}

void reduceGlare(ReadbackStrip *strip, int width, int height) {
    PglState *state = pglContext();
    if (width < 2) return;
    if (width >= 18) {
        reduceStripTarget(strip, width, height);
        return;
    }
    bindStripTexture(strip->targetBase, strip->targetWidth, strip->targetHeight);
    __pglFlushVertices();
    unsigned *call = state->packet;
    state->packet += 4;
    call[0] = DMA_CALL;
    call[1] = (unsigned)strip->packets[width - 2];
    call[2] = call[3] = 0;
}

void storeStripSample(ReadbackStrip *strip, float intensity, int width, int height) {
    float level = intensity * (width * height) * 0.25f;
    pgluSetTarget(strip->base, 64, strip->height);
    int position = strip->position;
    int x = position & 63;
    int y = position / 64;
    pglEnable(PGL_BLEND);
    pglAlphaFunc(PGL_BLEND_SOURCE, 0.0f);
    pglColor4f(level, level, level, 1.0f);
    pglTexRecti(x, y, x + 1, y + 1, 0, 0, 0, 0);
}
