#include "loader/bigint.h"

BigIntBody &BigIntBody::addMagnitude(const BigIntBody &rhs) {
    unsigned int size = len < rhs.len ? rhs.len : len;
    reserve(size, true);
    unsigned int carry = 0;
    for (unsigned int i = 0; i < size + 1; ++i) {
        long sum = carry;
        sum += word(i);
        sum += rhs.word(i);
        setWord(i, sum);
        carry = (unsigned int)(sum >> 32);
    }
    return *this;
}

BigIntBody &BigIntBody::operator+=(const BigIntBody &rhs) {
    if (sign == rhs.sign)
        addMagnitude(rhs);
    else if (rhs.compareMagnitude(*this) <= 0)
        subtractMagnitude(rhs);
    else {
        BigIntBody tmp(rhs);
        tmp.subtractMagnitude(*this);
        swap(tmp);
    }
    return *this;
}
