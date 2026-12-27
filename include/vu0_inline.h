/* PlayStation 2 VU0 (COP2) macro-mode inline-assembly wrappers. */
#ifndef GT3_VU0_INLINE_H
#define GT3_VU0_INLINE_H

#include <eetypes.h>

/* Synchronization, status, reset, and microprogram dispatch. */

static __inline__ void vu0_vnop(void) {
    __asm__ volatile("vnop");
}

static __inline__ void vu0_vnop_nop(void) {
    __asm__ volatile("vnop\n\tnop");
}

static __inline__ void vu0_vwaitq(void) {
    __asm__ volatile("vwaitq");
}

static __inline__ unsigned int vu0_cfc2_status(void) {
    unsigned int status;
    __asm__ volatile("cfc2.ni %0, $vi29" : "=r"(status));
    return status;
}

static __inline__ unsigned int vu0_cfc2_fbrst(void) {
    unsigned int control;
    __asm__ volatile("cfc2.ni %0, $vi28" : "=r"(control));
    return control;
}

static __inline__ void vu0_ctc2_fbrst(unsigned int control) {
    __asm__ volatile("ctc2.ni %0, $vi28" : : "r"(control));
}

static __inline__ void vu0_reset_both_units(void) {
    unsigned int control;
    __asm__ volatile("cfc2.ni %0, $vi28\n\t"
                     "ori %0, %0, 0x202\n\t"
                     "ctc2.ni %0, $vi28" : "=r"(control));
}

static __inline__ unsigned int vu0_cfc2_clip(void) {
    unsigned int flags;
    __asm__ volatile("cfc2.ni %0, $vi18" : "=r"(flags));
    return flags;
}

static __inline__ unsigned int vu0_vnop_cfc2_clip(void) {
    unsigned int flags;
    __asm__ volatile("vnop\n\tcfc2.ni %0, $18" : "=r"(flags));
    return flags;
}

#define VU0_CFC2_STATUS(out) \
    __asm__ volatile("cfc2.ni %0, $vi29" : "=r"(out))

#define VU0_CFC2_FBRST(out) \
    __asm__ volatile("cfc2.ni %0, $vi28" : "=r"(out))

#define VU0_CTC2_FBRST(val) \
    __asm__ volatile("ctc2.ni %0, $vi28" : : "r"(val))

#define VU0_CTC2_NI_VI(val, vi) \
    __asm__ volatile("ctc2.ni %0, $vi%1" : : "r"(val), "i"(vi))

#define VU0_CTC2_I_VI(val, vi) \
    __asm__ volatile("ctc2.i %0, $vi%1" : : "r"(val), "i"(vi))

#define VU0_VCALLMS_120() \
    __asm__ volatile("vcallms 0x120")

/* Quadword transfers between EE GPRs, memory, and VU0 registers. */

#define VU0_QMTC2_NI(val, vf) \
    __asm__ volatile("qmtc2.ni %0, $vf%1" : : "r"(val), "i"(vf))

#define VU0_QMTC2_I(val, vf) \
    __asm__ volatile("qmtc2.i %0, $vf%1" : : "r"(val), "i"(vf))

#define VU0_QMFC2_NI(out, vf) \
    __asm__ volatile("qmfc2.ni %0, $vf%1" : "=r"(out) : "i"(vf))

#define VU0_QMFC2_I_VF1(out) \
    __asm__ volatile("qmfc2.i %0, vf1" : "=r"(out))

#define VU0_LQC2_MEM(vf, mem) \
    __asm__ volatile("lqc2 $vf%1, %0" : : "m"(mem), "i"(vf))

#define VU0_LQC2_4_20_23(m0, m1, m2, m3) \
    __asm__ volatile("lqc2 $vf20,%0\n\t" \
                     "lqc2 $vf21,%1\n\t" \
                     "lqc2 $vf22,%2\n\t" \
                     "lqc2 $vf23,%3"     \
                     : : "m"(m0), "m"(m1), "m"(m2), "m"(m3))

#define VU0_LQC2_SPR_VF3_VF4(base) \
    __asm__ volatile("lqc2 $vf3,2944(%0)\n\t" \
                     "lqc2 $vf4,2960(%0)" : : "r"(base))

#define VU0_SQC2_MEM(vf, mem) \
    __asm__ volatile("sqc2 $vf%1, %0" : "=m"(mem) : "i"(vf))

#define VU0_SQC2_PTR(vf, ptr) \
    __asm__ volatile("sqc2 $vf%1, 0(%0)" : : "r"(ptr), "i"(vf) : "memory")

#define VU0_SQC2_WAIT3(vf, mem) \
    __asm__ volatile("sqc2 $vf%1, %0\n\tvnop\n\tvnop\n\tvnop" : "=m"(mem) : "i"(vf))

#define VU0_SQC2_PTR_WAIT3(vf, ptr) \
    __asm__ volatile("sqc2 $vf%1, 0(%0)\n\tvnop\n\tvnop\n\tvnop" : : "r"(ptr), "i"(vf) : "memory")

#define VU0_SQC2_MATRIX24_TO_PACKET(packet) \
    __asm__ __volatile__("vnop\n\t"               \
                         "sqc2 $vf24,16(%0)\n\t"  \
                         "sqc2 $vf25,32(%0)\n\t"  \
                         "sqc2 $vf26,48(%0)\n\t"  \
                         "sqc2 $vf27,64(%0)"      \
                         : : "r"(packet) : "memory")

/* Matrix stack and VU0 data-memory cursor transfers. */

#define VU0_STORE_CURRENT_SLOT(address) \
    __asm__ volatile("ctc2.i %0, $vi10\n\t"           \
                     "vsqi.xyzw $vf28, ($vi10++)\n\t" \
                     "vsqi.xyzw $vf29, ($vi10++)\n\t" \
                     "vsqi.xyzw $vf30, ($vi10++)\n\t" \
                     "vsqi.xyzw $vf31, ($vi10++)\n\t" \
                     "vnop\n\t"                       \
                     "vnop" : : "r"(address))

#define VU0_PUSH_CURRENT_VI(pointer) ({                                   \
        __asm__ volatile("vsqi.xyzw $vf28, ($vi%0++)" : : "i"(pointer));  \
        __asm__ volatile("vsqi.xyzw $vf29, ($vi%0++)" : : "i"(pointer));  \
        __asm__ volatile("vsqi.xyzw $vf30, ($vi%0++)" : : "i"(pointer));  \
        __asm__ volatile("vsqi.xyzw $vf31, ($vi%0++)" : : "i"(pointer));  \
    })

#define VU0_POP_CURRENT_VI(pointer) ({                                    \
        __asm__ volatile("vlqd.xyzw $vf31, (--$vi%0)" : : "i"(pointer));  \
        __asm__ volatile("vlqd.xyzw $vf30, (--$vi%0)" : : "i"(pointer));  \
        __asm__ volatile("vlqd.xyzw $vf29, (--$vi%0)" : : "i"(pointer));  \
        __asm__ volatile("vlqd.xyzw $vf28, (--$vi%0)" : : "i"(pointer));  \
    })

#define VU0_MOVE_CURRENT_TO_20_23() \
    do {                                              \
        __asm__ volatile("vmove $vf20, $vf28");       \
        __asm__ volatile("vmove $vf21, $vf29");       \
        __asm__ volatile("vmove $vf22, $vf30");       \
        __asm__ volatile("vmove $vf23, $vf31");       \
    } while (0)

#define VU0_LOAD_PARKED_20_23(slot) \
    do {                                              \
        __asm__ volatile("ctc2.i %0, $vi10" : : "r"(slot)); \
        __asm__ volatile("vlqi $vf20, ($vi10++)");    \
        __asm__ volatile("vlqi $vf21, ($vi10++)");    \
        __asm__ volatile("vlqi $vf22, ($vi10++)");    \
        __asm__ volatile("vlqi $vf23, ($vi10++)");    \
        __asm__ volatile("vnop");                     \
        __asm__ volatile("vnop");                     \
    } while (0)

/* Vector arithmetic, clipping, projection, and fixed-point conversion. */

#define VU0_VMOVE_XYZW(dst, src) \
    __asm__ volatile("vmove.xyzw $vf%0, $vf%1" : : "i"(dst), "i"(src))

#define VU0_VMOVE_XYW(dst, src) \
    __asm__ volatile("vmove.xyw $vf%0, $vf%1" : : "i"(dst), "i"(src))

#define VU0_VMOVE_ZW(dst, src) \
    __asm__ volatile("vmove.zw $vf%0, $vf%1" : : "i"(dst), "i"(src))

#define VU0_VMR32_XYZW(dst, src) \
    __asm__ volatile("vmr32.xyzw $vf%0, $vf%1" : : "i"(dst), "i"(src))

#define VU0_VMUL_XYZW(dst, a, b) \
    __asm__ volatile("vmul.xyzw $vf%0, $vf%1, $vf%2" : : "i"(dst), "i"(a), "i"(b))

#define VU0_VMULX_XYZW(dst, a, b) \
    __asm__ volatile("vmulx.xyzw $vf%0, $vf%1, $vf%2x" : : "i"(dst), "i"(a), "i"(b))

#define VU0_VMULY_XYZW(dst, a, b) \
    __asm__ volatile("vmuly.xyzw $vf%0, $vf%1, $vf%2y" : : "i"(dst), "i"(a), "i"(b))

#define VU0_VMULZ_XYZW(dst, a, b) \
    __asm__ volatile("vmulz.xyzw $vf%0, $vf%1, $vf%2z" : : "i"(dst), "i"(a), "i"(b))

#define VU0_VADD(dst, a, b) \
    __asm__ volatile("vadd $vf%0, $vf%1, $vf%2" : : "i"(dst), "i"(a), "i"(b))

#define VU0_VADD_XYZW(dst, a, b) \
    __asm__ volatile("vadd.xyzw $vf%0, $vf%1, $vf%2" : : "i"(dst), "i"(a), "i"(b))

#define VU0_VADDW_Z(dst, a, b) \
    __asm__ volatile("vaddw.z $vf%0, $vf%1, $vf%2w" : : "i"(dst), "i"(a), "i"(b))

#define VU0_VSUB_XYZW(dst, a, b) \
    __asm__ volatile("vsub.xyzw $vf%0, $vf%1, $vf%2" : : "i"(dst), "i"(a), "i"(b))

#define VU0_VSUB_XYZ(dst, a, b) \
    __asm__ volatile("vsub.xyz $vf%0, $vf%1, $vf%2" : : "i"(dst), "i"(a), "i"(b))

#define VU0_VSUB_XYW(dst, a, b) \
    __asm__ volatile("vsub.xyw $vf%0, $vf%1, $vf%2" : : "i"(dst), "i"(a), "i"(b))

#define VU0_VSUB_XY(dst, a, b) \
    __asm__ volatile("vsub.xy $vf%0, $vf%1, $vf%2" : : "i"(dst), "i"(a), "i"(b))

#define VU0_VSUBW_XYZW(dst, a, b) \
    __asm__ volatile("vsubw.xyzw $vf%0, $vf%1, $vf%2w" : : "i"(dst), "i"(a), "i"(b))

#define VU0_VSUBW_Z(dst, a, b) \
    __asm__ volatile("vsubw.z $vf%0, $vf%1, $vf%2w" : : "i"(dst), "i"(a), "i"(b))

#define VU0_VSUBW_XZ(dst, a, b) \
    __asm__ volatile("vsubw.xz $vf%0, $vf%1, $vf%2w" : : "i"(dst), "i"(a), "i"(b))

#define VU0_VSUBX_Z(dst, a, b) \
    __asm__ volatile("vsubx.z $vf%0, $vf%1, $vf%2x" : : "i"(dst), "i"(a), "i"(b))

#define VU0_VMINI_XYZW(dst, a, b) \
    __asm__ volatile("vmini.xyzw $vf%0, $vf%1, $vf%2" : : "i"(dst), "i"(a), "i"(b))

#define VU0_VDIV_W(vf) \
    __asm__ volatile("vdiv Q, $vf0w, $vf%0w" : : "i"(vf))

#define VU0_VDIV_X(vf) \
    __asm__ volatile("vdiv Q, $vf0w, $vf%0x" : : "i"(vf))

#define VU0_VDIV_Y(vf) \
    __asm__ volatile("vdiv Q, $vf0w, $vf%0y" : : "i"(vf))

#define VU0_VDIV_Z(vf) \
    __asm__ volatile("vdiv Q, $vf0w, $vf%0z" : : "i"(vf))

#define VU0_VMULQ_XYZW(dst, src) \
    __asm__ volatile("vmulq.xyzw $vf%0, $vf%1, Q" : : "i"(dst), "i"(src))

#define VU0_VMULQ_X(dst, src) \
    __asm__ volatile("vmulq.x $vf%0, $vf%1, Q" : : "i"(dst), "i"(src))

#define VU0_VMULQ_Y(dst, src) \
    __asm__ volatile("vmulq.y $vf%0, $vf%1, Q" : : "i"(dst), "i"(src))

#define VU0_VMULQ_Z(dst, src) \
    __asm__ volatile("vmulq.z $vf%0, $vf%1, Q" : : "i"(dst), "i"(src))

#define VU0_VADDQ_X(dst, src) \
    __asm__ volatile("vaddq.x $vf%0, $vf%1, Q" : : "i"(dst), "i"(src))

#define VU0_VADDQ_Y(dst, src) \
    __asm__ volatile("vaddq.y $vf%0, $vf%1, Q" : : "i"(dst), "i"(src))

#define VU0_VADDQ_Z(dst, src) \
    __asm__ volatile("vaddq.z $vf%0, $vf%1, Q" : : "i"(dst), "i"(src))

#define VU0_VFTOI4_XYZW(dst, src) \
    __asm__ volatile("vftoi4.xyzw $vf%0, $vf%1" : : "i"(dst), "i"(src))

#define VU0_VCLIPW_XYZW(vf) \
    __asm__ volatile("vclipw.xyzw $vf%0, $vf%0w" : : "i"(vf))

#define VU0_VCLIPW_XYZ(vf) \
    __asm__ volatile("vclipw.xyz $vf%0, $vf%0w" : : "i"(vf))

#define VU0_VOPMULA_XYZ(a, b) \
    __asm__ volatile("vopmula.xyz ACC, $vf%0, $vf%1" : : "i"(a), "i"(b))

#define VU0_VOPMSUB_XYZ(dst, a, b) \
    __asm__ volatile("vopmsub.xyz $vf%0, $vf%1, $vf%2" : : "i"(dst), "i"(a), "i"(b))

#define VU0_VMULAW_XYZW(a, b) \
    __asm__ volatile("vmulaw.xyzw ACC, $vf%0, $vf%1w" : : "i"(a), "i"(b))

#define VU0_VMADDA_XYZW(a, b) \
    __asm__ volatile("vmadda.xyzw ACC, $vf%0, $vf%1" : : "i"(a), "i"(b))

#define VU0_VMADDX_XYZW(dst, a, b) \
    __asm__ volatile("vmaddx.xyzw $vf%0, $vf%1, $vf%2x" : : "i"(dst), "i"(a), "i"(b))

#define VU0_VMULAX_XYZ(a, b) \
    __asm__ volatile("vmulax.xyz ACC, $vf%0, $vf%1x" : : "i"(a), "i"(b))

#define VU0_VMADDAY_XYZ(a, b) \
    __asm__ volatile("vmadday.xyz ACC, $vf%0, $vf%1y" : : "i"(a), "i"(b))

#define VU0_VMADDZ_XYZ(dst, a, b) \
    __asm__ volatile("vmaddz.xyz $vf%0, $vf%1, $vf%2z" : : "i"(dst), "i"(a), "i"(b))

#define VU0_VMULAX_XYZW(a, b) \
    __asm__ volatile("vmulax.xyzw ACC, $vf%0, $vf%1x" : : "i"(a), "i"(b))

#define VU0_VMADDAY_XYZW(a, b) \
    __asm__ volatile("vmadday.xyzw ACC, $vf%0, $vf%1y" : : "i"(a), "i"(b))

#define VU0_VMADDZ_XYZW(dst, a, b) \
    __asm__ volatile("vmaddz.xyzw $vf%0, $vf%1, $vf%2z" : : "i"(dst), "i"(a), "i"(b))

/* Compound VU0 transform, clip, projection, and lighting sequences. */

#define VU0_PROJECT_VF(v) \
    __asm__ volatile("vdiv Q, $vf0w, $vf%0w\n\t"       \
                     "vmini.xyzw $vf%0, $vf%0, $vf21\n\t" \
                     "vwaitq\n\t"                      \
                     "vmulq.xyzw $vf%0, $vf%0, Q" : : "i"(v))

#define VU0_TO_VIEWPORT_VF(v) \
    __asm__ volatile("vmulaw.xyzw ACC, $vf22, $vf0w\n\t" \
                     "vmadd.xyzw $vf%0, $vf%0, $vf23" : : "i"(v))

#define VU0_COMPOSE_MV_FINISH() \
    __asm__ volatile("vmulw.xyzw $vf24, $vf1, $vf0w\n\t" \
                     "vmulw.xyzw $vf25, $vf2, $vf0w\n\t" \
                     "vmulw.xyzw $vf26, $vf3, $vf0w")

#define VU0_PROJECT_VERTEX_DEPTH() \
    __asm__ volatile("vdiv Q, $vf0w, $vf1w\n\t"          \
                     "vmini.xyzw $vf1, $vf1, $vf21\n\t"  \
                     "vwaitq\n\t"                        \
                     "vmulq.xyzw $vf1, $vf1, Q\n\t"      \
                     "vminiw.z $vf1, $vf1, $vf0w\n\t"    \
                     "vmaxx.z $vf1, $vf1, $vf3x\n\t"     \
                     "vmulaw.xyzw ACC, $vf22, $vf0w\n\t" \
                     "vmadd.xyzw $vf1, $vf1, $vf23\n\t"  \
                     "vftoi0.xyzw $vf1, $vf1")

#define VU0_TRANSFORM_CLIP_VCLIPW() \
    __asm__ volatile("vmulax.xyzw ACC, $vf24, $vf1x\n\t"  \
                     "vmadday.xyzw ACC, $vf25, $vf1y\n\t" \
                     "vmaddaz.xyzw ACC, $vf26, $vf1z\n\t" \
                     "vmaddw.xyzw $vf1, $vf27, $vf0w\n\t" \
                     "vclipw.xyzw $vf1, $vf1w")

#define VU0_TRANSFORM_CLIP_GUARD_VCLIPW() \
    __asm__ volatile("vmulax.xyzw ACC, $vf24, $vf1x\n\t"  \
                     "vmadday.xyzw ACC, $vf25, $vf1y\n\t" \
                     "vmaddaz.xyzw ACC, $vf26, $vf1z\n\t" \
                     "vmaddw.xyzw $vf1, $vf27, $vf0w\n\t" \
                     "vmul.xyzw $vf2, $vf1, $vf20\n\t"    \
                     "vclipw.xyzw $vf1, $vf1w")

#define VU0_MUL_GUARD_VCLIPW() \
    __asm__ volatile("vmul.xyzw $vf2, $vf16, $vf20\n\tvclipw.xyzw $vf2, $vf2w")

#define VU0_TRANSFORM_2D_CLIP() \
    __asm__ volatile("vmulax.xyzw ACC, $vf24, $vf1x\n\t"  \
                     "vmadday.xyzw ACC, $vf25, $vf1y\n\t" \
                     "vmaddw.xyzw $vf1, $vf27, $vf0w")

#define VU0_ROTATE_MV16() \
    __asm__ volatile("vmulax ACC,$vf28,$vf16x\n\t"  \
                     "vmadday ACC,$vf29,$vf16y\n\t" \
                     "vmaddz $vf16,$vf30,$vf16z")

#define VU0_TRANSFORM_MV16_POINT() \
    __asm__ volatile("vmulax ACC,$vf28,$vf16x\n\t"  \
                     "vmadday ACC,$vf29,$vf16y\n\t" \
                     "vmaddaz ACC,$vf30,$vf16z\n\t" \
                     "vmaddw $vf16,$vf31,$vf0w")

#define VU0_TRANSFORM_MV16_QUAD() \
    __asm__ volatile("vmulax ACC,$vf28,$vf16x\n\t"  \
                     "vmadday ACC,$vf29,$vf16y\n\t" \
                     "vmaddaz ACC,$vf30,$vf16z\n\t" \
                     "vmaddw $vf16,$vf31,$vf16w")

#define VU0_TRANSFORM_BODY16() \
    __asm__ volatile("vmulax ACC,$vf20,$vf16x\n\t"  \
                     "vmadday ACC,$vf21,$vf16y\n\t" \
                     "vmaddaz ACC,$vf22,$vf16z\n\t" \
                     "vmaddw $vf16,$vf23,$vf16w")

#define VU0_ROTATE_BODY16_20() \
    __asm__ volatile("vmulax ACC,$vf20,$vf16x\n\t"  \
                     "vmadday ACC,$vf21,$vf16y\n\t" \
                     "vmaddz $vf16,$vf22,$vf16z")

#define VU0_ROTATE_BODY16_24() \
    __asm__ volatile("vmulax ACC,$vf24,$vf16x\n\t"  \
                     "vmadday ACC,$vf25,$vf16y\n\t" \
                     "vmaddz $vf16,$vf26,$vf16z")

#define VU0_MOVE_20_23_TO_24_27() \
    __asm__ volatile("vmove $vf24,$vf20\n\t" \
                     "vmove $vf25,$vf21\n\t" \
                     "vmove $vf26,$vf22\n\t" \
                     "vmove $vf27,$vf23")

#define VU0_BUILD_YAW_ROTATION_456() \
    do {                                                       \
        __asm__ volatile("vaddy.x $vf4, $vf0, $vf1y");         \
        __asm__ volatile("vadd.y $vf4, $vf0, $vf0");           \
        __asm__ volatile("vsubx.z $vf4, $vf0, $vf1x");         \
        __asm__ volatile("vadd.xz $vf5, $vf0, $vf0");          \
        __asm__ volatile("vaddw.y $vf5, $vf0, $vf0w");         \
        __asm__ volatile("vaddx.x $vf6, $vf0, $vf1x");         \
        __asm__ volatile("vadd.y $vf6, $vf0, $vf0");           \
        __asm__ volatile("vaddy.z $vf6, $vf0, $vf1y");         \
    } while (0)

#define VU0_TRANSPOSE_VIEW_20_22(a, b, c) ({                   \
        u_long128 x_, y_, z_, low_, high_, tail_;              \
        __asm__ volatile("qmfc2.ni %0, $vf20\n\t"              \
                         "qmfc2.ni %1, $vf21\n\t"              \
                         "qmfc2.ni %2, $vf22\n\t"              \
                         "pextlw %3, %1, %0\n\t"               \
                         "pextuw %4, %1, %0\n\t"               \
                         "pextlw %5, $0, %2\n\t"               \
                         "pextuw %2, $0, %2\n\t"               \
                         "pcpyld %0, %5, %3\n\t"               \
                         "pcpyud %1, %3, %5\n\t"               \
                         "pcpyld %2, %2, %4\n\t"               \
                         "qmtc2.ni %0, $vf%6\n\t"              \
                         "qmtc2.ni %1, $vf%7\n\t"              \
                         "qmtc2.ni %2, $vf%8"                  \
                         : "=r"(x_), "=r"(y_), "=r"(z_),       \
                           "=r"(low_), "=r"(high_), "=r"(tail_) \
                         : "i"(a), "i"(b), "i"(c));            \
    })

/* Unpack four RGBA bytes to floats normalized by 1/255 (0x3b808081). */
#define VU0_UNPACK_RGBA_NORM255(rgba, color) \
    __asm__ volatile("pextlb %0, $0, %1\n\t"          \
                     "pextlh %0, $0, %0\n\t"          \
                     "vnop\n\t"                       \
                     "qmtc2.ni %0, $vf1\n\t"          \
                     "vitof0.xyzw $vf1, $vf1\n\t"     \
                     "li %0, %2\n\t"                  \
                     "qmtc2.ni %0, $vf2\n\t"          \
                     "vmulx.xyzw $vf1, $vf1, $vf2x\n\t" \
                     "qmfc2.ni %0, $vf1"              \
                     : "=r"(rgba) : "r"(color), "i"(0x3b808081))

/* Particle modulo-wrap helpers in vf1/vf2/vf3. */
#define VU0_WRAP_PREP_SPAN(bits, span) \
    __asm__ volatile("mfc1 %0, %1\n\t"         \
                     "qmtc2.ni %0, $vf2\n\t"   \
                     "vdiv Q, $vf0w, $vf2x"    \
                     : "=r"(bits) : "f"(span))

#define VU0_WRAP_REMAINDER(bits, offset) \
    __asm__ volatile("mfc1 %0, %1\n\t"         \
                     "qmtc2.ni %0, $vf1\n\t"   \
                     "vwaitq\n\t"              \
                     "vmulq $vf3, $vf1, Q\n\t" \
                     "vftoi0 $vf3, $vf3\n\t"   \
                     "vitof0 $vf3, $vf3\n\t"   \
                     "vmul $vf3, $vf3, $vf2\n\t" \
                     "vsub $vf3, $vf1, $vf3"   \
                     : "=r"(bits) : "f"(offset))

#define VU0_WRAP_READ_RESULT(bits, result) \
    __asm__ volatile("qmfc2.ni %0, $vf3\n\t"   \
                     "mtc1 %0, %1" : "=r"(bits), "=f"(result))

/* Emitter sprite clip, projection, and clamped hexagon vertex helpers. */
#define VU0_EMITTER_CLIP_POINT(point, scratch, xBits, yBits) \
    __asm__ volatile("pextlw %0,%0,%2\n\t"            \
                     "pextlw %1,%1,%3\n\t"            \
                     "pextlw %0,%1,%0\n\t"            \
                     "qmtc2.ni %0,$vf1\n\t"           \
                     "vmulax ACC,$vf24,$vf1x\n\t"     \
                     "vmadday ACC,$vf25,$vf1y\n\t"    \
                     "vmaddaz ACC,$vf26,$vf1z\n\t"    \
                     "vmaddw $vf1,$vf27,$vf0w\n\t"    \
                     "vclipw $vf1,$vf1w"              \
                     : "+&r"(point), "+&r"(scratch)   \
                     : "r"(xBits), "r"(yBits))

#define VU0_EMITTER_PROJECT_VF1() \
    __asm__ volatile("vdiv Q,$vf0w,$vf1w\n\t"         \
                     "vmini $vf1,$vf1,$vf21\n\t"      \
                     "vwaitq\n\t"                     \
                     "vmulq $vf1,$vf1,Q\n\t"          \
                     "vmulaw ACC,$vf22,$vf0w\n\t"     \
                     "vmadd $vf1,$vf1,$vf23")

#define VU0_EMITTER_CLAMP_BOUNDS() \
    __asm__ volatile("vsub.x $vf2,$vf4,$vf3\n\t"      \
                     "vadd.y $vf2,$vf4,$vf3")

#define VU0_EMITTER_TEX_ORIGIN() \
    __asm__ volatile("vsub $vf1,$vf1,$vf4\n\t"        \
                     "vadd.x $vf1,$vf1,$vf3\n\t"      \
                     "vsub.y $vf1,$vf1,$vf3")

#define VU0_EMITTER_ADD_FTOI4() \
    __asm__ volatile("vadd $vf6,$vf1,$vf5\n\t"        \
                     "vftoi4 $vf6,$vf6" : : : "memory")

#define VU0_EMITTER_ADD_MAX_Y_VF2X_FTOI4() \
    __asm__ volatile("vadd $vf6,$vf1,$vf5\n\t"        \
                     "vmaxx.y $vf6,$vf6,$vf2x\n\t"    \
                     "vftoi4 $vf6,$vf6" : : : "memory")

#define VU0_EMITTER_ADD_MAX_Y_VF0X_FTOI4() \
    __asm__ volatile("vadd $vf6,$vf1,$vf5\n\t"        \
                     "vmaxx.y $vf6,$vf6,$vf0x\n\t"    \
                     "vftoi4 $vf6,$vf6" : : : "memory")

#define VU0_EMITTER_SUB_MAX_XY_VF2_FTOI4() \
    __asm__ volatile("vsub $vf6,$vf1,$vf5\n\t"        \
                     "vmax.xy $vf6,$vf6,$vf2\n\t"     \
                     "vftoi4 $vf6,$vf6" : : : "memory")

#define VU0_EMITTER_SUB_MAX_X_VF2_FTOI4() \
    __asm__ volatile("vsub $vf6,$vf1,$vf5\n\t"        \
                     "vmax.x $vf6,$vf6,$vf2\n\t"      \
                     "vftoi4 $vf6,$vf6" : : : "memory")

#define VU0_EMITTER_SUB_MAX_XY_VF0X_FTOI4() \
    __asm__ volatile("vsub $vf6,$vf1,$vf5\n\t"        \
                     "vmaxx.xy $vf6,$vf6,$vf0x\n\t"   \
                     "vftoi4 $vf6,$vf6" : : : "memory")

#define VU0_EMITTER_SUB_MAX_X_VF0X_FTOI4() \
    __asm__ volatile("vsub $vf6,$vf1,$vf5\n\t"        \
                     "vmaxx.x $vf6,$vf6,$vf0x\n\t"    \
                     "vftoi4 $vf6,$vf6" : : : "memory")

#endif /* GT3_VU0_INLINE_H */
