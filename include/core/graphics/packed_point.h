#ifndef CORE_GRAPHICS_PACKED_POINT_H
#define CORE_GRAPHICS_PACKED_POINT_H

namespace ModelSet {

/* A point in packed model data, which need not be aligned. */
struct PackedPoint {
    long xy;
    int z;
} __attribute__((packed));

}

#endif
