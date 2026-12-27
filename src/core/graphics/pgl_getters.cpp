#include "core/graphics/pgl_state.h"
#include "core/graphics/pgl.h"
#include "core/graphics/pgl_display.h"
#include "core/graphics/pgl_matrix.h"

extern "C" {
void pglSetTextureTransform(const float *matrix) {
    PglState *pgl = pglContext();
    copyMatrix(pgl->textureTransform, matrix);
}

void pglProjectionScale(float scale) {
    PglState *pgl = pglContext();
    pgl->projectionScale = scale;
}

int pglGetDrawState() {
    PglState *pgl = pglContext();
    switch ((int)pgl->scanmsk.mask) {
    case 0: return PGL_MASK_NONE;
    case 2: return PGL_MASK_EVEN_LINES;
    case 3: return PGL_MASK_ODD_LINES;
    }
    return PGL_MASK_NONE;
}

int pglGetRGB() {
    PglState *pgl = pglContext();
    return pgl->red | (pgl->green << 8) | (pgl->blue << 16);
}

void pglGetTransformOffset(float *offset) {
    PglState *pgl = pglContext();
    offset[0] = pgl->viewportOffset[3];
    offset[1] = pgl->viewportScale[3];
    offset[2] = pgl->viewportMin[3];
}

int pglGetField() {
    PglState *pgl = pglContext();
    if (pglDisplay.frame != 1)
        return PGL_FULL_FRAME;
    if (pgl->interlaced)
        return PGL_SHIFTED_FRAME;
    return pgl->field == 0 ? PGL_UPPER_FIELD : PGL_LOWER_FIELD;
}

void pglGetDrawBuffer(int *base, int *format, int *width, int *height) {
    PglState *pgl = pglContext();
    *width = pgl->drawBuffer.width;
    *height = pgl->drawBuffer.height;
    *base = pgl->drawBuffer.image.fields.base << 6;
    *format = pgl->drawBuffer.image.fields.format;
}

int pglGetDrawMode() {
    PglState *pgl = pglContext();
    return pgl->drawMode;
}

void pglGetScissor(int *x, int *y, int *width, int *height) {
    PglState *pgl = pglContext();
    *x = pgl->scissorX;
    *y = pgl->scissorY;
    *width = pgl->scissorWidth;
    *height = pgl->scissorHeight;
    if (pgl->halfHeight) {
        *y *= 2;
        *height *= 2;
    }
}
}
