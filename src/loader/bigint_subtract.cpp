#include "loader/bigint.h"

BigIntBody &BigIntBody::subtractMagnitude(const BigIntBody &rhs) {
    unsigned int borrow = 0;
    unsigned int size = len;
    for (unsigned int i = 0; i < size; ++i) {
        unsigned int sub = rhs.word(i) + borrow;
        if (sub < borrow)
            continue;
        unsigned int left = word(i);
        unsigned int difference = left - sub;
        borrow = difference > left;
        setWord(i, difference);
    }
    return *this;
}

BigIntBody &BigIntBody::operator-=(const BigIntBody &rhs) {
    if (sign != rhs.sign)
        addMagnitude(rhs);
    else if (rhs.compareMagnitude(*this) <= 0)
        subtractMagnitude(rhs);
    else {
        BigIntBody tmp(rhs);
        tmp.subtractMagnitude(*this);
        swap(tmp);
        negate();
    }
    return *this;
}
