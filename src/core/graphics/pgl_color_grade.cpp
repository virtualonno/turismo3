#include "core/graphics/pgl.h"
#include "core/graphics/pgl_packet.h"
#include "core/graphics/pgl_state.h"

extern "C" {
/* Writes a 24-bit palette that stretches the levels between low and high and
   bends each channel by its tint. */
void uploadTintClut(int base, float red, float green, float blue, float low, float high);
void pglLoadPaletteIndices(int base);
void drawColorMatrix(unsigned int texture, unsigned int frame, int stride, unsigned int work,
                     unsigned int clut, unsigned int indices, unsigned long scissor,
                     unsigned int red, unsigned int green, unsigned int blue);

#define PACK_CHANNELS(red, green, blue) ((red) | ((green) << 8) | ((blue) << 16))

/* Tints the frame through a palette, then blends each channel with luminance. */
void applyColorGrade(float red, float green, float blue, float low, float high,
                     float saturation, int work) {
    PglState *pgl = pglContext();
    int texture = (int)pgl->image.TBP0 << 6;
    int frame = pgl->frame.fields.base << 11, stride = pgl->frame.fields.stride;
    PglBuffer *buffer = &pgl->drawBuffer;
    unsigned long scissor = (((unsigned long)buffer->height - 1) << 48) |
                            (((unsigned long)buffer->width - 1) << 16);
    int clut = work + 2048, indices = work + 2304;
    uploadTintClut(clut, red, green, blue, low, high);
    pglLoadPaletteIndices(indices);
    saturation = minimum(saturation * 128.0f, 255.0f);
    float gray = maximum(128.0f - saturation, 0.0f);
    float redGray = gray * 0.3f, greenGray = gray * 0.59f, blueGray = gray * 0.11f;
    float redOwn = clamp(saturation + redGray, 0.0f, 255.0f);
    float greenOwn = clamp(saturation + greenGray, 0.0f, 255.0f);
    float blueOwn = clamp(saturation + blueGray, 0.0f, 255.0f);
    drawColorMatrix(texture, frame, stride, work, clut, indices, scissor,
                    PACK_CHANNELS((int)redOwn, (int)redGray, (int)redGray),
                    PACK_CHANNELS((int)greenGray, (int)greenOwn, (int)greenGray),
                    PACK_CHANNELS((int)blueGray, (int)blueGray, (int)blueOwn));
}
}
