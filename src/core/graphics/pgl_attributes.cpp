#include "ps2_hw.h"
#include "core/graphics/pgl_state.h"
#include "core/graphics/pgl.h"
#include <string.h>

/* The groups of state a caller can save, as bits of the pushed mask. */
enum {
    PGL_DRAW_BUFFER_BIT = 0x1, PGL_DEPTH_BUFFER_BIT = 0x2, PGL_ACCUM_BUFFER_BIT = 0x4,
    PGL_FOG_BIT = 0x40, PGL_VIEWPORT_BIT = 0x80, PGL_SCISSOR_BIT = 0x800
};

/* Entries are packed without padding, so they move byte by byte. */
#define POP_ATTRIBUTE(value) do { \
        top -= sizeof(value); \
        memcpy(&(value), top, sizeof(value)); \
    } while (0)

#define POP_BYTE(value) do { \
        int byte = *(signed char *)--top; \
        (value) = byte; \
    } while (0)

/* The rectangle starts at scissorX; the four words are saved together. */
struct PglScissorBox { int x, y, width, height; };
#define SCISSOR_BOX(state) (*(PglScissorBox *)&(state)->scissorX)
#define REGISTER_BITS(field) (*(unsigned long *)&(field))

/* A register shadow or a pair of words at any address. */
struct PglPackedLong { unsigned long value __attribute__((packed)); };
#define PACKED_LONG(address) (((PglPackedLong *)(address))->value)

#define PUSH_ATTRIBUTE(value) do { \
        memcpy(top, &(value), sizeof(value)); \
        top += sizeof(value); \
    } while (0)

/* Scalars are read first, then stored and passed over as one step. */
#define APPEND_BYTE(byte) do { *top++ = (byte); } while (0)
#define APPEND_LONG(bits) do { \
        PACKED_LONG(top) = (bits); \
        top += sizeof(unsigned long); \
    } while (0)

#define PUSH_BYTE(value) do { \
        int byte = (value); \
        APPEND_BYTE(byte); \
    } while (0)

#define PUSH_REGISTER(field) do { \
        unsigned long bits = PACKED_LONG(&(field)); \
        APPEND_LONG(bits); \
    } while (0)

/* The corner and the size of the rectangle are each saved as one long. */
#define PUSH_SCISSOR_BOX(state) do { \
        unsigned long corner = PACKED_LONG(&(state)->scissorX); \
        unsigned long size = PACKED_LONG(&(state)->scissorWidth); \
        PACKED_LONG(top) = corner; \
        PACKED_LONG(top + sizeof(corner)) = size; \
        top += sizeof(corner) + sizeof(size); \
    } while (0)

/* Queues the registers behind the given bits for the next flush. */
#define MARK_DIRTY(bits) do { pgl->dirty |= (bits); } while (0)
#define MARK_DEPTH_DIRTY() do { \
        pgl->dirty |= 0x80008L; \
        pglUpdateDepthRange(pgl); \
    } while (0)

float floatMaximum = 3.40282347e+38f;
char *attributeTop = 0;
void setSceneFogRange(float start, float end);

extern "C" void pglPushAttrib(int mask) {
    PglState *pgl = pglContext();
    char *top = attributeTop;
    if (mask & PGL_FOG_BIT) {
        PUSH_ATTRIBUTE(pgl->fogNear);
        PUSH_ATTRIBUTE(pgl->fogFar);
        PUSH_REGISTER(pgl->red);
    }
    if (mask & PGL_SCISSOR_BIT) {
        PUSH_REGISTER(pgl->scissor);
    }
    if (mask & PGL_VIEWPORT_BIT) {
        PUSH_SCISSOR_BOX(pgl);
        PUSH_ATTRIBUTE(pgl->nearDepth);
        PUSH_ATTRIBUTE(pgl->farDepth);
    }
    if (mask & PGL_DEPTH_BUFFER_BIT) {
        PUSH_REGISTER(pgl->zbuf);
        PUSH_ATTRIBUTE(pgl->depthScale);
        PUSH_BYTE(pgl->depthEnabled);
        PUSH_BYTE(pgl->depthMask);
    }
    if (mask & PGL_DRAW_BUFFER_BIT) {
        PUSH_REGISTER(pgl->offsetX);
        PUSH_REGISTER(pgl->scanmsk);
        PUSH_BYTE(pgl->interlaced);
        PUSH_BYTE(pgl->halfHeight);
        PUSH_ATTRIBUTE(pgl->drawBuffer);
    }
    if (mask & PGL_ACCUM_BUFFER_BIT) {
        PUSH_ATTRIBUTE(pgl->readBuffer);
        PUSH_ATTRIBUTE(pgl->clearAccum);
    }
    PUSH_ATTRIBUTE(mask);
    attributeTop = top;
}

extern "C" void pglPopAttrib() {
    PglState *pgl = pglContext();
    char *top = attributeTop;
    int mask;
    POP_ATTRIBUTE(mask);
    if (mask & PGL_ACCUM_BUFFER_BIT) {
        POP_ATTRIBUTE(pgl->clearAccum);
        POP_ATTRIBUTE(pgl->readBuffer);
    }
    if (mask & PGL_DRAW_BUFFER_BIT) {
        POP_ATTRIBUTE(pgl->drawBuffer);
        pglDrawBuffer(pgl->drawBuffer.image.fields.base << 6, pgl->drawBuffer.image.fields.format,
                      pgl->drawBuffer.width, pgl->drawBuffer.height);
        POP_BYTE(pgl->halfHeight);
        POP_BYTE(pgl->interlaced);
        POP_ATTRIBUTE(pgl->scanmsk);
        POP_ATTRIBUTE(REGISTER_BITS(pgl->offsetX));
        MARK_DIRTY(0x4000020002L);
    }
    if (mask & PGL_DEPTH_BUFFER_BIT) {
        POP_BYTE(pgl->depthMask);
        POP_BYTE(pgl->depthEnabled);
        POP_ATTRIBUTE(pgl->depthScale);
        POP_ATTRIBUTE(pgl->zbuf);
        MARK_DEPTH_DIRTY();
        if (pgl->depthEnabled)
            pglEnable(PGL_DEPTH_TEST);
        else
            pglDisable(PGL_DEPTH_TEST);
    }
    if (mask & PGL_VIEWPORT_BIT) {
        POP_ATTRIBUTE(pgl->farDepth);
        POP_ATTRIBUTE(pgl->nearDepth);
        POP_ATTRIBUTE(SCISSOR_BOX(pgl));
        pglUpdateScissor(pgl);
        pglUpdateDepthRange(pgl);
    }
    if (mask & PGL_SCISSOR_BIT) {
        POP_ATTRIBUTE(pgl->scissor);
        MARK_DIRTY(0x100010L);
    }
    if (mask & PGL_FOG_BIT) {
        POP_ATTRIBUTE(REGISTER_BITS(pgl->red));
        POP_ATTRIBUTE(pgl->fogFar);
        POP_ATTRIBUTE(pgl->fogNear);
        setSceneFogRange(pgl->fogNear, pgl->fogFar);
        MARK_DIRTY(1L << 35);
    }
    attributeTop = top;
}
