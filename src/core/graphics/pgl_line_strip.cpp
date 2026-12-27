#include "ps2_hw.h"
#include "core/graphics/pgl.h"
#include "core/graphics/pgl_packet.h"
#include "core/graphics/pgl_project.h"
#include "core/graphics/pgl_state.h"
#include "core/graphics/pgl_vu.h"

/* Draws a connected line through model points at zero depth, in the current
   color. A segment whose ends both lie outside one clip plane is not drawn. */
extern "C" void pglDrawLineStrip2fv(const float *vertices, int count) {
    PglState *pgl = pglContext();
    if (count < 2) return;
    if (pgl->matrixDirty) pgluUpdateMatrix(pgl);
    unsigned long prim = (pgl->primitive & ~GS_PRIM_TME & 0xffff) | 2;
    unsigned int *packet = pgl->packet;
    openPacket(pgl, packet, count + 3);
    SET_REGISTER(packet + 4, 0x2400000000000001L, 1);
    SET_REGISTER_WORDS(packet + 8, pgl->color, 0x3f800000, prim);
    PglRegisterWrite *out = (PglRegisterWrite *)(packet + 12);
    PUT_REGISTER(out, GIF_PACKED_AD(count), GS_REG_XYZF2);
    VU_LOAD(23, pgl->viewportScale);
    VU_LOAD(22, pgl->viewportOffset);
    VU_LOAD(21, pgl->viewportMin);
    VU_LOAD(20, pgl->viewportMax);
    /* A w of 2048.0f (0x45000000) becomes, in fixed point, the bit that stops a
       vertex from drawing the segment it ends. */
    u_long128 skip;
    EE_BUILD_LINE_SKIP_W2048(skip);
    VU0_QMTC2_I(skip, 9);
    unsigned int previous = 0;
    do {
        long xy;
        EE_LDL_LDR_MEM(xy, *(const UnalignedPoint *)vertices);
        vertices += 2;
        VU0_QMTC2_NI(xy, 1);
        VU0_TRANSFORM_2D_CLIP();
        VU0_VDIV_W(1);
        VU0_VMINI_XYZW(2, 1, 21);
        VU0_VCLIPW_XYZW(1);
        VuVector clip;
        VU_STORE(1, &clip);
        VU_WAIT();
        VU_WAIT();
        VU_WAIT();
        int w = *(int *)&clip.w;
        VU_WAIT();
        unsigned int flags = vu0_cfc2_clip();
        CORRECT_CLIP_FLAGS(flags, w);
        unsigned int outside = flags;
        vu0_vwaitq();
        VU0_VMULQ_XYZW(2, 2);
        VU0_TO_VIEWPORT_VF(2);
        if (previous & outside)
            VU0_VADD_XYZW(2, 2, 9);
        VU0_VFTOI4_XYZW(2, 2);
        previous = outside;
        --count;
        VU_STORE(2, out);
        ++out;
    } while (count);
}
