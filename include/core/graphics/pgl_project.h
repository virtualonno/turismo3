#ifndef CORE_GRAPHICS_PGL_PROJECT_H
#define CORE_GRAPHICS_PGL_PROJECT_H

/* VU0 holds the current matrix in vf28-vf31 and parks the other two modes in its memory.
   These bring the clip matrix up to date, then load the viewport, the projection or the
   model matrix into vf20-vf23. */
extern "C" {
void pgluSyncMatrix(void);
void pgluLoadViewport(void);
void pgluLoadProjectionMatrix(void);
void pgluLoadModelMatrix(void);
}

/* Projects points through the clip matrix that pgluLoadClipMatrix leaves in
   vf24-vf27. It also loads the clip scale, the largest view coordinates and the
   viewport into vf20-vf23. The point travels in vf16. */
extern "C" void pgluLoadClipMatrix(void);

/* The two doublewords of an unaligned vector; a point has only a word of the
   second. */
struct UnalignedPoint {
    long xy __attribute__((packed));
    int z;
};
struct UnalignedVector {
    long xy __attribute__((packed)), zw __attribute__((packed));
};

/* Keep the unaligned doubleword load as one assembly statement so the
   depth load stays ordered after it. */
#define LOAD_POINT(point) do { \
        long xy_, z_; \
        __asm__ volatile("vnop"); \
        __asm__ volatile("ldl %0, 7+%1\n\tldr %0, %1" \
                         : "=r"(xy_) : "m"(*(const UnalignedPoint *)(point))); \
        z_ = ((const UnalignedPoint *)(point))->z; \
        __asm__ volatile("pcpyld %0, %0, %1" : "+r"(z_) : "r"(xy_)); \
        __asm__ volatile("qmtc2.ni %0, $vf16" : : "r"(z_)); \
    } while (0)
#define STORE_UNALIGNED(out) do { \
        long xy_, zw_; \
        __asm__ volatile("qmfc2.ni %0, $vf16" : "=r"(xy_)); \
        __asm__ volatile("pcpyud %0, %1, %1" : "=r"(zw_) : "r"(xy_)); \
        ((UnalignedVector *)(out))->xy = xy_; \
        ((UnalignedVector *)(out))->zw = zw_; \
    } while (0)
#define STORE_PROJECTED(out) __asm__ volatile("sqc2 $vf16, %0" : "=m"(out))

#define TO_CLIP_SPACE() \
    __asm__ volatile("vmulax.xyzw ACC, $vf24, $vf16x\n\t" \
                     "vmadday.xyzw ACC, $vf25, $vf16y\n\t" \
                     "vmaddaz.xyzw ACC, $vf26, $vf16z\n\t" \
                     "vmaddw.xyzw $vf16, $vf27, $vf0w")
#define DIVIDE_BY_W() \
    __asm__ volatile("vdiv Q, $vf0w, $vf16w\n\t" \
                     "vmini.xyzw $vf16, $vf16, $vf21\n\t" \
                     "vwaitq\n\t" \
                     "vmulq.xyzw $vf16, $vf16, Q")
#define TO_VIEWPORT() \
    __asm__ volatile("vmulaw.xyzw ACC, $vf22, $vf0w\n\t" \
                     "vmadd.xyzw $vf16, $vf16, $vf23")
/* GS coordinates keep four bits of fraction. */
#define TO_GS_FIXED() __asm__ volatile("vftoi4.xyzw $vf16, $vf16")

/* Negative w swaps each pair of opposite planes in the clip flags. */
#define CORRECT_CLIP_FLAGS(flags, w) do { \
        if ((w) < 0) (flags) = ((flags) >> 1 | 0x2a) ^ ((flags) << 1 | 0x15); \
        (flags) &= 0x3f; \
    } while (0)

/* Draws a triangle fan at scissor-relative pixel positions. Texels are sampled
   at their centers. Texture coordinates and colors are optional; without
   colors the fan takes the current one. */
extern "C" void pgluDrawScreenFan(const float *vertices, const float *texCoords,
                                  const unsigned int *colors, unsigned int count);

#endif
