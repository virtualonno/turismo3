#include "ps2_hw.h"
#include "core/graphics/pgl_project.h"

extern "C" {
/* Returns the view-volume planes that exclude a point, given as float bits. */
int pgluClipPoint(unsigned long x, unsigned long y, unsigned long z);
}

int pgluClipPoint(unsigned long x, unsigned long y, unsigned long z) {
    int clip[4] __attribute__((aligned(16)));
    unsigned int flags;
    y <<= 32;
    y |= x;
    EE_PCPYLD_INPLACE(z, y);
    VU0_QMTC2_I(z, 1);
    VU0_TRANSFORM_CLIP_VCLIPW();
    VU0_SQC2_WAIT3(1, clip);
    int w = clip[3];
    flags = vu0_vnop_cfc2_clip();
    CORRECT_CLIP_FLAGS(flags, w);
    return flags;
}

#define CLIP_CORNER(a, b, c) \
    pgluClipPoint(((unsigned int *)(a))[0], ((unsigned int *)(b))[1], ((unsigned int *)(c))[2])
#define TEST_CORNER(a, b, c) do {        \
        outside &= CLIP_CORNER(a, b, c); \
        if (!outside) return 1;          \
    } while (0)

/* A box is hidden only when one plane excludes all eight corners. */
int testBodyBounds(float *low, float *high) {
    pgluLoadClipMatrix();
    int outside = CLIP_CORNER(low, low, low) & 0x3f;
    if (!outside) return 1;
    TEST_CORNER(high, high, high);
    TEST_CORNER(low, low, high);
    TEST_CORNER(high, high, low);
    TEST_CORNER(low, high, low);
    TEST_CORNER(high, low, high);
    TEST_CORNER(low, high, high);
    TEST_CORNER(high, low, low);
    return 0;
}
