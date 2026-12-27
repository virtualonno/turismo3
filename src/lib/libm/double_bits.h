#ifndef DOUBLE_BITS_H
#define DOUBLE_BITS_H

/* PlayStation 2 Tool Chain 2.0 math library (libm). */
union DoubleBits {
    double d;
    struct {
        unsigned int lo;
        unsigned int hi;
    } w;
};

#endif
