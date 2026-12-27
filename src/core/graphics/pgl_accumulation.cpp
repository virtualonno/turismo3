#include "core/graphics/pgl_state.h"
#include "core/graphics/pgl_packet.h"
#include "core/graphics/pgl_buffer.h"

extern "C" {
/* Draws into the accumulation buffer, scaling the scissor from the draw buffer's size. */
void pglTargetAccum(PglState *state) {
    int frame = (state->readBuffer.image.fields.format << 24)
        | (state->readBuffer.image.fields.stride << 16)
        | (state->readBuffer.image.fields.base >> 5);
    int left = (int)state->scissor.SCAX0 * state->readBuffer.width / state->drawBuffer.width;
    int right = ((int)state->scissor.SCAX1 + 1) * state->readBuffer.width / state->drawBuffer.width - 1;
    int top = (int)state->scissor.SCAY0 * state->readBuffer.height / state->drawBuffer.height;
    int bottom = ((int)state->scissor.SCAY1 + 1) * state->readBuffer.height / state->drawBuffer.height - 1;
    PglRegisterWrite *packet = (PglRegisterWrite *)state->packet;
    openPacket(state, packet, 4);
    PglRegisterWrite *out = packet + 1;
    PUT_REGISTER(out, GIF_PACKED_AD(3), GS_REG_AD);
    PUT_REGISTER(out, frame, GS_REG_FRAME_1);
    PUT_REGISTER_WORDS(out, (right << 16) | left, (bottom << 16) | top, GS_REG_SCISSOR_1);
    SET_REGISTER_WORDS(out, state->readBuffer.left, state->readBuffer.top, GS_REG_XYOFFSET_1);
    state->dirty |= DIRTY_CONTEXT1(DIRTY_FRAME | DIRTY_XYOFFSET | DIRTY_SCISSOR);
}

/* Blends a constant over the accumulation buffer, in 64-pixel columns. */
void pglScaleAccum(PglState *state, int blend, float value) {
    unsigned long prim = GS_PRIM_SPRITE | GS_PRIM_ABE;
    long fixed = (int)clamp(value * 128.0f, 0.0f, 255.0f);
    PglRegisterWrite *packet = (PglRegisterWrite *)state->packet;
    PglRegisterWrite *out = packet + 2;
    PUT_REGISTER(out, 0, GS_REG_DTHE);
    PUT_REGISTER(out, 0, GS_REG_TEST_1);
    PUT_REGISTER_WORDS(out, blend, fixed, GS_REG_ALPHA_1);
    PUT_REGISTER(out, prim, GS_REG_PRIM);
    PUT_REGISTER_WORDS(out, 0xffffffff, 0x3f800000, GS_REG_RGBAQ);
    int count = 5;
    unsigned long start = *(const unsigned int *)&state->readBuffer.left;
    unsigned long end = (state->readBuffer.left + 1024) | (state->readBuffer.bottom << 16);
    do {
        PUT_REGISTER(out, start, GS_REG_XYZ3);
        PUT_REGISTER(out, end, GS_REG_XYZ2);
        count += 2;
        start += 1024;
        end += 1024;
    } while ((unsigned short)start < state->readBuffer.right);
    openPacket(state, packet, count + 1);
    SET_REGISTER(packet + 1, GIF_PACKED_AD(count), GS_REG_AD);
    state->dirty |= DIRTY_DTHE | DIRTY_CONTEXT1(DIRTY_ALPHA | DIRTY_TEST);
}

struct RgbaqWrite {
    unsigned int color, q;
    unsigned long reg;
};

#define PUT_RGBAQ(cursor, rgba, qBits) do { \
        RgbaqWrite *entry = (RgbaqWrite *)(cursor)++; \
        entry->color = (rgba); \
        entry->q = (qBits); \
        entry->reg = GS_REG_RGBAQ; \
    } while (0)

/* Blends one buffer over another in 64-pixel columns, sampling texel centers.
   The offsets shift the target lines and the source texels, in 1/16 units. */
void pglAccumulate(PglState *state, const PglBuffer *target, const PglBuffer *source,
                   int blend, float value, int lineOffset, int texelOffset) {
    unsigned long prim = GS_PRIM_SPRITE | GS_PRIM_TME | GS_PRIM_ABE | GS_PRIM_FST;
    long fixed = (int)clamp(value * 128.0f, 0.0f, 255.0f);
    PglRegisterWrite *packet = (PglRegisterWrite *)state->packet;
    PglRegisterWrite *tag = packet + 1;
    PglRegisterWrite *out = packet + 2;
    PUT_REGISTER(out, 0, GS_REG_TEXFLUSH);
    PUT_REGISTER(out, 0, GS_REG_DTHE);
    PUT_REGISTER(out, 0, GS_REG_TEST_1);
    PUT_REGISTER_WORDS(out, blend, fixed, GS_REG_ALPHA_1);
    PUT_REGISTER(out, 1, GS_REG_TEX1_1);
    PUT_REGISTER(out, (unsigned long)source->image.fields.base
                          | (unsigned long)source->image.fields.stride << 14
                          | (unsigned long)source->image.fields.format << 20
                          | 10UL << 26 | 10UL << 30 | 1UL << 34,
                 GS_REG_TEX0_1);
    PUT_REGISTER(out, 0, GS_REG_CLAMP_1);
    PUT_REGISTER(out, prim, GS_REG_PRIM);
    PUT_RGBAQ(out, 0x80808080, 0x3f800000);
    unsigned int left = target->left;
    unsigned int right = left + 1024;
    unsigned int top = target->top;
    unsigned int bottom = target->bottom;
    unsigned int sourceHeight = source->height;
    unsigned int targetHeight = target->height;
    unsigned int srcTop = 6 * sourceHeight / targetHeight + texelOffset;
    unsigned int srcBottom = (bottom - top + 6) * sourceHeight / targetHeight + texelOffset;
    unsigned int sourceWidth = source->width;
    unsigned int targetWidth = target->width;
    do {
        unsigned int srcLeft = (left - target->left + 6) * sourceWidth / targetWidth;
        unsigned int srcRight = (right - target->left + 6) * sourceWidth / targetWidth;
        PUT_REGISTER(out, (srcTop << 16) | srcLeft, GS_REG_UV);
        PUT_REGISTER(out, ((top + lineOffset) << 16) | left, GS_REG_XYZ3);
        PUT_REGISTER(out, (srcBottom << 16) | srcRight, GS_REG_UV);
        PUT_REGISTER(out, ((bottom + lineOffset) << 16) | right, GS_REG_XYZ2);
        left += 1024;
        right += 1024;
    } while (left < target->right);
    int count = ((unsigned int)out - (unsigned int)tag) >> 4;
    openPacket(state, packet, count);
    SET_REGISTER(tag, GIF_PACKED_AD(count - 1), GS_REG_AD);
    state->dirty |= DIRTY_DTHE | DIRTY_CONTEXT1(DIRTY_ALPHA | DIRTY_TEST | DIRTY_CLAMP |
                                                  DIRTY_TEX1 | DIRTY_TEX0);
}

/* Drops the subpixel part of the frame origin. */
void pglAlignOffset(PglState *state) {
    unsigned long offset = *(unsigned long *)&state->offsetX & ~0x0000000f0000000fL;
    unsigned int *packet = state->packet;
    packet[0] = DMA_CNT | 2;
    packet[1] = 0;
    packet[2] = VIF_FLUSH;
    packet[3] = VIF_DIRECT | 2;
    state->packet = packet + 12;
    PglRegisterWrite *cursor = (PglRegisterWrite *)(packet + 4);
    PUT_REGISTER(cursor, 0x1000000000008001L, GS_REG_AD);
    PUT_REGISTER(cursor, offset, GS_REG_XYOFFSET_1);
    state->dirty |= DIRTY_CONTEXT1(DIRTY_XYOFFSET);
}

/* The field filters mix each line with its neighbors in half-weighted passes. */
void pglBlendBuffers(int mode, float factor) {
    PglState *pgl = pglContext();
    pglTexFlush();
    __pglFlushVertices();
    switch ((unsigned int)mode) {
    case PGL_ACCUM_ADD:
        pglTargetAccum(pgl);
        if (factor > 0.0f)
            pglAccumulate(pgl, &pgl->readBuffer, &pgl->drawBuffer, PGL_BLEND_ADD_FIXED, factor, 0, 0);
        else
            pglAccumulate(pgl, &pgl->readBuffer, &pgl->drawBuffer, PGL_BLEND_SUBTRACT_FIXED, -factor, 0, 0);
        break;
    case PGL_ACCUM_LOAD:
        pglTargetAccum(pgl);
        pglAccumulate(pgl, &pgl->readBuffer, &pgl->drawBuffer, PGL_BLEND_SOURCE_FIXED, factor, 0, 0);
        break;
    case PGL_ACCUM_OFFSET:
        pglTargetAccum(pgl);
        if (factor > 0.0f)
            pglScaleAccum(pgl, PGL_BLEND_ADD_FIXED, factor);
        else
            pglScaleAccum(pgl, PGL_BLEND_SUBTRACT_FIXED, -factor);
        break;
    case PGL_ACCUM_MULTIPLY:
        pglTargetAccum(pgl);
        pglScaleAccum(pgl, PGL_BLEND_DESTINATION_FIXED, factor);
        break;
    case PGL_ACCUM_RETURN:
        pglAlignOffset(pgl);
        pglAccumulate(pgl, &pgl->drawBuffer, &pgl->readBuffer, PGL_BLEND_SOURCE_FIXED, factor, 0, 0);
        break;
    case PGL_ACCUM_BLEND:
        pglTargetAccum(pgl);
        pglAccumulate(pgl, &pgl->readBuffer, &pgl->drawBuffer, PGL_BLEND_FIXED, factor, 0, 0);
        break;
    case PGL_ACCUM_BLEND_ALPHA:
        pglTargetAccum(pgl);
        pglAccumulate(pgl, &pgl->readBuffer, &pgl->drawBuffer, PGL_BLEND_ALPHA, factor, 0, 0);
        break;
    case PGL_ACCUM_FILTER_FIELDS:
        pglTargetAccum(pgl);
        if (pgl->field == 0) {
            pglAccumulate(pgl, &pgl->readBuffer, &pgl->drawBuffer, PGL_BLEND_SOURCE_FIXED, 1.0f, 0, 16);
            pglAccumulate(pgl, &pgl->readBuffer, &pgl->drawBuffer, PGL_BLEND_FIXED, 0.5f, 16, 16);
            pglAccumulate(pgl, &pgl->readBuffer, &pgl->drawBuffer, PGL_BLEND_FIXED, factor, 0, 0);
        } else if (pgl->interlaced) {
            pglAccumulate(pgl, &pgl->readBuffer, &pgl->drawBuffer, PGL_BLEND_SOURCE_FIXED, 1.0f, 0, 0);
            pglAccumulate(pgl, &pgl->readBuffer, &pgl->drawBuffer, PGL_BLEND_FIXED, 0.5f, 0, 16);
        } else {
            pglAccumulate(pgl, &pgl->readBuffer, &pgl->drawBuffer, PGL_BLEND_SOURCE_FIXED, 1.0f, 0, 0);
            pglAccumulate(pgl, &pgl->readBuffer, &pgl->drawBuffer, PGL_BLEND_FIXED, 0.5f, -16, 0);
            pglAccumulate(pgl, &pgl->readBuffer, &pgl->drawBuffer, PGL_BLEND_FIXED, factor, 0, 16);
        }
        break;
    case PGL_ACCUM_FILTER_FIELDS_REVERSED:
        pglTargetAccum(pgl);
        if (pgl->field == 0) {
            pglAccumulate(pgl, &pgl->readBuffer, &pgl->drawBuffer, PGL_BLEND_SOURCE_FIXED, 1.0f, 0, 0);
            pglAccumulate(pgl, &pgl->readBuffer, &pgl->drawBuffer, PGL_BLEND_FIXED, 0.5f, -16, 0);
            pglAccumulate(pgl, &pgl->readBuffer, &pgl->drawBuffer, PGL_BLEND_FIXED, factor, 0, 16);
        } else if (pgl->interlaced) {
            pglAccumulate(pgl, &pgl->readBuffer, &pgl->drawBuffer, PGL_BLEND_SOURCE_FIXED, 1.0f, 0, 0);
            pglAccumulate(pgl, &pgl->readBuffer, &pgl->drawBuffer, PGL_BLEND_FIXED, 0.5f, 16, 16);
        } else {
            pglAccumulate(pgl, &pgl->readBuffer, &pgl->drawBuffer, PGL_BLEND_SOURCE_FIXED, 1.0f, 0, 16);
            pglAccumulate(pgl, &pgl->readBuffer, &pgl->drawBuffer, PGL_BLEND_FIXED, 0.5f, 16, 16);
            pglAccumulate(pgl, &pgl->readBuffer, &pgl->drawBuffer, PGL_BLEND_FIXED, factor, 0, 0);
        }
        break;
    }
}
}
