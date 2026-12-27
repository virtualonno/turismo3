#ifndef CORE_GRAPHICS_PGL_VU_H
#define CORE_GRAPHICS_PGL_VU_H

/* The current matrix lives in vf28-vf31 and the composed one in vf24-vf27.
   VU0 data memory keeps the matrix of each mode in its own slot and, above
   them, one stack per mode, whose pointers stay in vi11-vi13. */
enum { VU_MODELVIEW = 4, VU_PROJECTION = 8, VU_TEXTURE = 12 };
enum { VU_MODELVIEW_STACK = 16, VU_PROJECTION_STACK = 80, VU_TEXTURE_STACK = 96 };

/* What a quadword load or store covers. */
struct VuVector { float x, y, z, w; };

/* A matrix operation is one statement: what surrounds it schedules and takes
   registers as if it were a single instruction. */

/* Lets a running VU0 microprogram finish. */
#define VU_WAIT() __asm__ volatile("vnop")

#define VU_STORE_SLOT(slot, a, b, c, d) \
    __asm__ volatile("ctc2.i %0, $vi10\n\t" \
                     "vsqi.xyzw $vf%1, ($vi10++)\n\t" \
                     "vsqi.xyzw $vf%2, ($vi10++)\n\t" \
                     "vsqi.xyzw $vf%3, ($vi10++)\n\t" \
                     "vsqi.xyzw $vf%4, ($vi10++)\n\t" \
                     "vnop\n\tvnop" : : "r"(slot), "i"(a), "i"(b), "i"(c), "i"(d))
#define VU_READ_SLOT(slot, a, b, c, d) \
    __asm__ volatile("ctc2.i %0, $vi10\n\t" \
                     "vlqi.xyzw $vf%1, ($vi10++)\n\t" \
                     "vlqi.xyzw $vf%2, ($vi10++)\n\t" \
                     "vlqi.xyzw $vf%3, ($vi10++)\n\t" \
                     "vlqi.xyzw $vf%4, ($vi10++)" : : "r"(slot), "i"(a), "i"(b), "i"(c), "i"(d))
#define VU_LOAD_SLOT(slot, a, b, c, d) \
    __asm__ volatile("ctc2.i %0, $vi10\n\t" \
                     "vlqi.xyzw $vf%1, ($vi10++)\n\t" \
                     "vlqi.xyzw $vf%2, ($vi10++)\n\t" \
                     "vlqi.xyzw $vf%3, ($vi10++)\n\t" \
                     "vlqi.xyzw $vf%4, ($vi10++)\n\t" \
                     "vnop\n\tvnop" : : "r"(slot), "i"(a), "i"(b), "i"(c), "i"(d))

/* Copies the current matrix to four other registers. */
#define VU_COPY_CURRENT(a, b, c, d) do { \
    __asm__ volatile("vmove.xyzw $vf%0, $vf28\n\t" \
                     "vmove.xyzw $vf%1, $vf29\n\t" \
                     "vmove.xyzw $vf%2, $vf30\n\t" \
                     "vmove.xyzw $vf%3, $vf31" : : "i"(a), "i"(b), "i"(c), "i"(d)); } while (0)

/* Brings one mode's matrix into vf20-vf23, from its slot unless it is current. */
#define VU_FETCH_MATRIX(state, mode, slot) do { \
        if ((state)->matrixMode == (mode)) \
            VU_COPY_CURRENT(20, 21, 22, 23); \
        else \
            VU_LOAD_SLOT(slot, 20, 21, 22, 23); \
    } while (0)

/* Multiplies a vector by a matrix; the last operand selects the vector whose
   w scales the translation, so vf0 transforms a point. */
#define VU_TRANSFORM(out, a, b, c, d, in, w) \
    __asm__ volatile("vmulax.xyzw ACC, $vf%1, $vf%5x\n\t" \
                     "vmadday.xyzw ACC, $vf%2, $vf%5y\n\t" \
                     "vmaddaz.xyzw ACC, $vf%3, $vf%5z\n\t" \
                     "vmaddw.xyzw $vf%0, $vf%4, $vf%6w" \
                     : : "i"(out), "i"(a), "i"(b), "i"(c), "i"(d), "i"(in), "i"(w))
/* Rotates a vector, without a translation. */
#define VU_ROTATE(out, a, b, c, in) ({ \
        __asm__ volatile("vmulax.xyzw ACC, $vf%0, $vf%1x" : : "i"(a), "i"(in)); \
        __asm__ volatile("vmadday.xyzw ACC, $vf%0, $vf%1y" : : "i"(b), "i"(in)); \
        __asm__ volatile("vmaddz.xyzw $vf%0, $vf%1, $vf%2z" : : "i"(out), "i"(c), "i"(in)); \
    })

/* Multiplies a vector by another, component by component. */
#define VU_SCALE(v, scale) __asm__ volatile("vmul.xyzw $vf%0, $vf%0, $vf%1" : : "i"(v), "i"(scale))
/* Scales a vector to unit length, through vf1. */
#define VU_NORMALIZE(v) ({ \
        __asm__ volatile("vmul.xyzw $vf1, $vf%0, $vf%0" : : "i"(v)); \
        __asm__ volatile("vaddy.x $vf1, $vf1, $vf1y"); \
        __asm__ volatile("vaddz.x $vf1, $vf1, $vf1z"); \
        __asm__ volatile("vrsqrt Q, $vf0w, $vf1x"); \
        __asm__ volatile("vwaitq"); \
        __asm__ volatile("vmulq.xyzw $vf%0, $vf%0, Q" : : "i"(v)); \
    })
/* Divides a homogeneous vector by its w. */
#define VU_DIVIDE(v) ({ \
        __asm__ volatile("vdiv Q, $vf0w, $vf%0w" : : "i"(v)); \
        __asm__ volatile("vwaitq"); \
        __asm__ volatile("vmulq.xyzw $vf%0, $vf%0, Q" : : "i"(v)); \
    })

#define PCPYLD(out, high, low) __asm__ volatile("pcpyld %0, %1, %2" : "=r"(out) : "r"(high), "r"(low))
#define PCPYUD(out, low, high) __asm__ volatile("pcpyud %0, %1, %2" : "=r"(out) : "r"(low), "r"(high))
/* Interleaves the words of two quadwords. */
#define INTERLEAVE_WORDS(low, high, b, a) \
    __asm__ volatile("pextlw %0, %z2, %3\n\tpextuw %1, %z2, %3" : "=&r"(low), "=r"(high) : "Jr"(b), "r"(a))

/* Transposes the rotation in vf20-vf22 into three registers. */
#define VU_TRANSPOSE(a, b, c) ({ \
        u_long128 x_, y_, z_, low_, high_, tail_, end_; \
        __asm__ volatile("qmfc2.ni %0, $vf20" : "=r"(x_)); \
        __asm__ volatile("qmfc2.ni %0, $vf21" : "=r"(y_)); \
        __asm__ volatile("qmfc2.ni %0, $vf22" : "=r"(z_)); \
        INTERLEAVE_WORDS(low_, high_, y_, x_); \
        INTERLEAVE_WORDS(tail_, end_, 0L, z_); \
        PCPYLD(x_, tail_, low_); \
        PCPYUD(y_, low_, tail_); \
        PCPYLD(z_, end_, high_); \
        __asm__ volatile("qmtc2.ni %0, $vf%1" : : "r"(x_), "i"(a)); \
        __asm__ volatile("qmtc2.ni %0, $vf%1" : : "r"(y_), "i"(b)); \
        __asm__ volatile("qmtc2.ni %0, $vf%1" : : "r"(z_), "i"(c)); \
    })

/* Inverts the rigid matrix in vf20-vf23 in place: transposes the rotation and
   rotates the negated translation back. */
#define VU_INVERT_RIGID() do { \
        __asm__ volatile("vsub.xyz $vf23, $vf0, $vf23"); \
        VU_TRANSPOSE(20, 21, 22); \
        __asm__ volatile("vmulax.xyz ACC, $vf20, $vf23x"); \
        __asm__ volatile("vmadday.xyz ACC, $vf21, $vf23y"); \
        __asm__ volatile("vmaddz.xyz $vf23, $vf22, $vf23z"); \
    } while (0)

#define VU_LOAD(v, address) __asm__ volatile("lqc2 $vf%1, %0" : : "m"(*(const VuVector *)(address)), "i"(v))
#define VU_STORE(v, address) __asm__ volatile("sqc2 $vf%1, %0" : "=m"(*(VuVector *)(address)) : "i"(v))

#endif
