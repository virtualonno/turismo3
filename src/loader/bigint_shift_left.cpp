#include "loader/bigint.h"

void BigIntBody::doubleValue() {
    if (len) {
        unsigned int carry = 0;
        for (unsigned int i = 0; i < len; ++i) {
            unsigned int value = data[i];
            data[i] = (value << 1) | carry;
            carry = value >> 31;
        }
        if (carry)
            (*this)[len] = 1;
    }
}

void BigIntBody::shiftLeft(unsigned int bits) {
    if (!bits) return;
    if (bits == 1) {
        doubleValue();
        return;
    }
    unsigned int words = bits >> 5;
    unsigned int shift = bits & 31;
    if (!shift) {
        reserve(len + words, false);
        memmove(data + words, data, len * sizeof(*data));
        memset(data, 0, words * sizeof(*data));
        len += words;
        return;
    }
    reserve(len + words + 1, true);
    unsigned int mask = 0xffffffffU << shift;
    unsigned int otherMask = ~mask;
    for (int i = len - 1; i >= 0; --i) {
        unsigned int value = data[i];
        unsigned int *dst = &data[i + words + 1];
        dst[0] = (dst[0] & mask) | (value >> (32 - shift));
        unsigned int *low = &data[i + words];
        *low = (*low & otherMask) | (value << shift);
    }
    data[words] &= mask;
    if (words)
        memset(data, 0, words * sizeof(*data));
    data[len + words] &= otherMask;
    if (data[len + words])
        len += words + 1;
    else
        len += words;
}
