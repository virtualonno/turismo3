#include "core/graphics/float_limits.h"
#include "gt3/edition.h"
#include "core/graphics/pgl_state.h"
#include "core/graphics/pgl.h"
#include "core/graphics/pgl_buffer.h"
#include <libgraph.h>

/* Depth comparisons in API order. */
unsigned char depthTests[4] __attribute__((section(".data"))) = {0, 1, 3, 2};

extern "C" {
void pglWaitForPath(int path);
void pglWaitForPaths() {
    pglWaitForPath(1);
    pglWaitForPath(2);
}

void pglReadBuffer(unsigned int base, int format, int width, int height) {
    PglState *pgl = pglContext();
    int x = (2048 - (width >> 1)) << 4;
    int y = (2048 - (height >> 1)) << 4;
    pgl->readBuffer.width = width;
    pgl->readBuffer.height = height;
    pgl->readBuffer.left = x;
    pgl->readBuffer.top = y;
    pgl->readBuffer.right = x + (width << 4);
    pgl->readBuffer.bottom = y + (height << 4);
    pgl->readBuffer.image.fields.base = base >> 6;
    pgl->readBuffer.image.fields.stride = width >> 6;
    pgl->readBuffer.image.fields.format = format;
}

/* Centers the buffer in the GS coordinate space and drops any half-height field. */
void pglDrawBuffer(unsigned int base, int format, int width, int height) {
    PglState *pgl = pglContext();
    int x = (2048 - (width >> 1)) << 4;
    int y = (2048 - (height >> 1)) << 4;
    pgl->drawBuffer.width = width;
    pgl->drawBuffer.height = height;
    pgl->drawBuffer.left = x;
    pgl->drawBuffer.top = y;
    pgl->drawBuffer.right = x + (width << 4);
    pgl->drawBuffer.bottom = y + (height << 4);
    pgl->drawBuffer.image.fields.base = base >> 6;
    pgl->drawBuffer.image.fields.stride = (width + 63) >> 6;
    pgl->drawBuffer.image.fields.format = format;
    pgl->frame.fields.base = base >> 11;
    pgl->frame.fields.stride = (width + 63) >> 6;
    pgl->frame.fields.format = format;
    pgl->offsetX = x;
    pgl->offsetY = y;
    pgl->dirty |= DIRTY_FRAME | DIRTY_XYOFFSET;
    pgl->halfHeight = 0;
    pglScissor(0, 0, width, height);
}

void pglUpdateDepthRange(PglState *state) {
    float middle = (state->nearDepth + state->farDepth) * 0.5f;
    state->viewportScale[2] = (state->nearDepth - state->farDepth) * state->depthScale * 0.5f;
    state->viewportOffset[2] = (1.0f - middle + state->depthOffset) * state->depthScale + (state->depthBias + 1.0f);
    state->depthValid = 0;
}

void pglDepthBuffer(unsigned int base, unsigned int format) {
    PglState *pgl = pglContext();
    switch (format) {
    case SCE_GS_PSMZ32: pgl->depthScale = 4294836224.0f; break;
    case SCE_GS_PSMZ24: pgl->depthScale = 16776191.0f; break;
    case SCE_GS_PSMZ16:
    case SCE_GS_PSMZ16S: pgl->depthScale = 65531.0f; break;
    }
    pgl->depthFog = (int)pgl->depthScale | 0xff000000;
    pgl->zbuf.ZBP = base >> 11;
    pgl->zbuf.PSM = format;
    pgl->dirty |= DIRTY_ZBUF;
    pglUpdateDepthRange(pgl);
}

void setHudBlend(int func) {
    PglState *pgl = pglContext();
    func = depthTests[func];
    pgl->depthFunc = func;
    if (pgl->depthEnabled) {
        pgl->test.ZTST = func;
        pgl->dirty |= DIRTY_TEST;
    }
}

void setHudBlendAmount(int func, float reference) {
    PglState *pgl = pglContext();
    pgl->test.ATST = func;
    pgl->test.AREF = (int)clamp(reference * 128.0f, 0.0f, 255.0f);
    pgl->dirty |= DIRTY_TEST;
}

void setModelBlendMode(int failure) {
    PglState *pgl = pglContext();
    pgl->test.AFAIL = failure;
    pgl->dirty |= DIRTY_TEST;
}

void pglAlphaFunc(int func, float ref) {
    PglState *pgl = pglContext();
    pgl->blend = func;
    pgl->fixedAlpha = (int)clamp(ref * 128.0f, 0.0f, 255.0f);
    pgl->dirty |= DIRTY_ALPHA;
}

void setModelAlphaMode(int func, float) {
    PglState *pgl = pglContext();
    if (func == PGL_GEQUAL)
        pgl->test.DATM = 1;
    else if (func == PGL_LESS)
        pgl->test.DATM = 0;
    pgl->dirty |= DIRTY_TEST;
}

void setModelBlendFactors(int func, int reference) {
    PglState *pgl = pglContext();
    pgl->test.ATST = func;
    pgl->test.AREF = reference;
    pgl->dirty |= DIRTY_TEST;
}

void pglBlendFixed(int func, int alpha) {
    PglState *pgl = pglContext();
    pgl->blend = func;
    pgl->fixedAlpha = alpha;
    pgl->dirty |= DIRTY_ALPHA;
}

void pglBlendFunc(unsigned char red, unsigned char green, unsigned char blue, unsigned char alpha) {
    unsigned int mask = 0;
    if (red) mask |= 0x000000ff;
    if (green) mask |= 0x0000ff00;
    if (blue) mask |= 0x00ff0000;
    if (alpha) mask |= 0xff000000;
    setHudWriteMask(mask);
}

void setHudWriteMask(unsigned int mask) {
    PglState *pgl = pglContext();
    pgl->frameMask = ~mask;
    pgl->dirty |= DIRTY_FRAME;
}

void pglDepthMask(unsigned char enable) {
    PglState *pgl = pglContext();
    pgl->depthMask = !enable;
    if (pgl->depthEnabled) {
        pgl->zbuf.ZMSK = pgl->depthMask;
        pgl->dirty |= DIRTY_ZBUF;
    }
}

/* Selects full frames, one of the two fields, or a field of a full frame. */
void pglField(int fieldMode) {
    PglState *pgl = pglContext();
    pgl->interlaced = 0;
    switch (fieldMode) {
    case PGL_FULL_FRAME:
        pgl->offsetY = pgl->drawBuffer.top;
        pgl->dirty |= DIRTY_XYOFFSET;
        pgl->halfHeight = 0;
        break;
    case PGL_CURRENT_FIELD:
        pgl->offsetY = pgl->drawBuffer.top + (pgl->field << 3);
        pgl->dirty |= DIRTY_XYOFFSET;
        pgl->halfHeight = 1;
        break;
    case PGL_OTHER_FIELD:
        pgl->offsetY = pgl->drawBuffer.top + ((1 - pgl->field) << 3);
        pgl->dirty |= DIRTY_XYOFFSET;
        pgl->halfHeight = 1;
        break;
    case PGL_UPPER_FIELD:
        pgl->offsetY = pgl->drawBuffer.top;
        pgl->dirty |= DIRTY_XYOFFSET;
        pgl->halfHeight = 1;
        break;
    case PGL_LOWER_FIELD:
        pgl->offsetY = pgl->drawBuffer.top + 8;
        pgl->dirty |= DIRTY_XYOFFSET;
        pgl->halfHeight = 1;
        break;
    case PGL_SHIFTED_FRAME:
        pgl->offsetY = pgl->drawBuffer.top + (pgl->field << 3);
        pgl->dirty |= DIRTY_XYOFFSET;
        pgl->interlaced = 1;
        pgl->halfHeight = 0;
        break;
    }
}

void setGraphOffset(float x, float y) {
    PglState *pgl = pglContext();
    float lines = 16.0f;
    if (pgl->halfHeight)
        lines = 8.0f;
    pgl->offsetX += (int)(x * 16.0f);
    pgl->offsetY += (int)(y * lines);
    pgl->dirty |= DIRTY_XYOFFSET;
}

#if !GT3_DISPLAY_FIELD_HEIGHT_OFFSET
/* Moves the frame origin down without regard to a half-height field. */
void setGraphOffsetY(float y) {
    PglState *pgl = pglContext();
    pgl->offsetY += (int)(y * 16.0f);
    pgl->dirty |= DIRTY_XYOFFSET;
}
#endif

void pglScissor(int x, int y, int width, int height) {
    PglState *pgl = pglContext();
    if (pgl->halfHeight) {
        y >>= 1;
        height >>= 1;
    }
    pgl->scissorX = x;
    pgl->scissorY = y;
    pgl->scissorWidth = width;
    pgl->scissorHeight = height;
    pglUpdateScissor(pgl);
}

void pglUpdateScissor(PglState *state) {
    int x = state->scissorX, y = state->scissorY;
    int width = state->scissorWidth, height = state->scissorHeight;
    state->scissor.SCAX0 = x;
    state->scissor.SCAY0 = y;
    state->scissor.SCAX1 = x + width - 1;
    state->scissor.SCAY1 = y + height - 1;
    state->dirty |= DIRTY_SCISSOR;
    state->viewportScale[0] = width * 0.5f;
    state->viewportScale[1] = -height * 0.5f;
    /* The frame origin is in sixteenths of a pixel. */
    state->viewportOffset[0] = (state->drawBuffer.left + x * 16 + width * 8) * 0.0625f;
    state->viewportOffset[1] = (state->drawBuffer.top + y * 16 + height * 8) * 0.0625f;
    state->depthValid = 0;
}
}

void setRaceScissor(int x, int y, int width, int height) {
    PglState *pgl = pglContext();
    if (pgl->halfHeight) {
        y >>= 1;
        height >>= 1;
    }
    pgl->scissor.SCAX0 = x;
    pgl->scissor.SCAY0 = y;
    pgl->scissor.SCAX1 = x + width - 1;
    pgl->scissor.SCAY1 = y + height - 1;
    pgl->dirty |= DIRTY_SCISSOR;
}

extern "C" void setModelDepthOffset(float offset) {
    PglState *pgl = pglContext();
    pgl->depthBias = offset;
    pglUpdateDepthRange(pgl);
}
