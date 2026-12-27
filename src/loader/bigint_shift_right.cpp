#include "loader/bigint.h"

void BigIntBody::halve() {
    if (len) {
        unsigned int carry = 0;
        for (int i = len - 1; i >= 0; --i) {
            unsigned int value = data[i];
            data[i] = carry | (value >> 1);
            carry = value << 31;
        }
        if (!data[len - 1])
            --len;
    }
}

void BigIntBody::shiftRight(unsigned int bits) {
    if (!bits) return;
    if (bits == 1) {
        halve();
        return;
    }
    unsigned int words = bits >> 5;
    unsigned int shift = bits & 31;
    if (words >= len) {
        len = 0;
        sign = POS;
        return;
    }
    if (!shift) {
        memmove(data, data + words, (len - words) * sizeof(*data));
        len -= words;
        return;
    }
    unsigned int mask = 0xffffffffU >> shift;
    unsigned int otherMask = ~mask;
    data[0] = data[words] >> shift;
    for (unsigned int i = words + 1; i < len; ++i) {
        unsigned int value = data[i];
        unsigned int *dst = &data[i - words - 1];
        dst[0] = (dst[0] & mask) | (value << (32 - shift));
        dst[1] = (dst[1] & otherMask) | (value >> shift);
    }
    data[len - words - 1] &= mask;
    if (!data[len - words - 1]) {
        if (len - words == 1)
            len = 0;
        else
            len = len - words - 1;
    } else
        len -= words;
}
