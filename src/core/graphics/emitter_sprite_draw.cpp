#include "ps2_hw.h"
#include "core/graphics/pgl_state.h"
#include "core/graphics/flare.h"
#include "core/graphics/pgl_packet.h"

extern "C" int drawEmitterSprite(float x, float y, float z, float size)
{
    int clipVec[4] __attribute__((aligned(16)));
    unsigned int *packet;
    float dx, dy;
    unsigned int xOffset, offset;
    u_long128 xBits;
    unsigned int yBits;
    unsigned int point;
    unsigned int scratch;
    int wBits;
    unsigned int clip;

    // Project world position through VU0 clip matrix (vf24..vf27) and reject clipped points.
    EE_MFC1_REG(xBits, x);
    EE_MFC1_REG(yBits, y);
    EE_MFC1_REG(point, z);
    scratch = 0x3f800000;
    VU0_EMITTER_CLIP_POINT(point, scratch, xBits, yBits);
    VU0_SQC2_PTR_WAIT3(1, clipVec);
    wBits = clipVec[3];
    clip = vu0_vnop_cfc2_clip();
    if (wBits < 0)
        clip = ((clip >> 1) | 0x2a) ^ ((clip << 1) | 0x15);
    if ((clip & 0x3f) != 0)
        return 0;

    // Perspective-divide into GS viewport coordinates and build the 6-vertex strip header.
    VU0_LQC2_SPR_VF3_VF4(0x70003000);
    VU0_EMITTER_PROJECT_VF1();
    packet = (unsigned int *)pglAppendGIFPacket(16);
    packet[0] = 2;
    packet[1] = 0x10000000;
    packet[2] = 238;
    packet[3] = 0;
    packet[12] = 0x8006;
    packet[13] = 0x20aa4000;
    packet[14] = 67;
    packet[15] = 0;
    packet[4] = 1;
    packet[5] = 0;
    packet[6] = 63;
    packet[7] = 0;
    packet[8] = 0x80808080;
    packet[9] = 0;
    packet[10] = 1;
    packet[11] = 0;

    // Emit six screen-space hexagon vertices clamped against viewport bounds in vf2.
    VU0_EMITTER_CLAMP_BOUNDS();
    dx = size * 0.58f;
    dy = size * 0.5f;
    EE_MFC1_REG(xOffset, dx);
    EE_MFC1_REG(offset, dy);
    EE_PEXTLW_INPLACE(offset, xOffset);
    VU0_QMTC2_NI(offset, 5);
    VU0_EMITTER_ADD_FTOI4();
    VU0_SQC2_PTR(6, packet + 20);
    VU0_EMITTER_SUB_MAX_XY_VF2_FTOI4();
    VU0_SQC2_PTR(6, packet + 60);

    EE_MFC1_REG(offset, -dy);
    EE_PEXTLW_INPLACE(offset, xOffset);
    VU0_QMTC2_NI(offset, 5);
    VU0_EMITTER_ADD_MAX_Y_VF2X_FTOI4();
    VU0_SQC2_PTR(6, packet + 52);
    VU0_EMITTER_SUB_MAX_X_VF2_FTOI4();
    VU0_SQC2_PTR(6, packet + 28);

    EE_MFC1_REG(offset, dx + dx);
    EE_PEXTLW_ZERO_INPLACE(offset);
    VU0_QMTC2_NI(offset, 5);
    VU0_EMITTER_ADD_FTOI4();
    VU0_SQC2_PTR(6, packet + 36);
    VU0_EMITTER_SUB_MAX_X_VF2_FTOI4();
    VU0_SQC2_PTR(6, packet + 44);

    // Emit matching texture coordinates relative to the sprite's viewport origin.
    VU0_EMITTER_TEX_ORIGIN();
    dy = size * 0.45f;
    EE_MFC1_REG(xOffset, dx);
    EE_MFC1_REG(offset, dy);
    EE_PEXTLW_INPLACE(offset, xOffset);
    VU0_QMTC2_NI(offset, 5);
    VU0_EMITTER_ADD_FTOI4();
    VU0_SQC2_PTR(6, packet + 16);
    VU0_EMITTER_SUB_MAX_XY_VF0X_FTOI4();
    VU0_SQC2_PTR(6, packet + 56);

    EE_MFC1_REG(offset, -dy);
    EE_PEXTLW_INPLACE(offset, xOffset);
    VU0_QMTC2_NI(offset, 5);
    VU0_EMITTER_ADD_MAX_Y_VF0X_FTOI4();
    VU0_SQC2_PTR(6, packet + 48);
    VU0_EMITTER_SUB_MAX_X_VF0X_FTOI4();
    VU0_SQC2_PTR(6, packet + 24);

    EE_MFC1_REG(offset, dx * 1.6f);
    VU0_QMTC2_NI(offset, 5);
    VU0_EMITTER_ADD_FTOI4();
    VU0_SQC2_PTR(6, packet + 32);
    VU0_EMITTER_SUB_MAX_X_VF0X_FTOI4();
    VU0_SQC2_PTR(6, packet + 40);

    return 1;
}
