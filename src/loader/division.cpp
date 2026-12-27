#include "loader/bigint.h"

BigIntBody &BigIntBody::divide(const BigIntBody &lhs, const BigIntBody &rhs, BigIntBody &remainder) {
    BigIntBody divisor(rhs);
    BigIntBody weight(1);
    remainder = lhs;
    *this = 0;
    int shift = 0;
    while (divisor.compare(remainder) < 0) {
        divisor.doubleValue();
        ++shift;
    }
    weight.shiftLeft(shift);
    while (rhs.compare(remainder) <= 0) {
        shift = 0;
        while (remainder.compare(divisor) < 0) {
            divisor.halve();
            ++shift;
        }
        weight.shiftRight(shift);
        remainder -= divisor;
        *this += weight;
    }
    sign = lhs.sign != rhs.sign ? NEG : POS;
    return *this;
}

BigIntBody &BigIntBody::divide(const BigIntBody &rhs, BigIntBody &remainder) {
    BigIntBody divisor(rhs);
    BigIntBody weight(1);
    swap(remainder);
    *this = 0;
    int shift = 0;
    while (divisor.compare(remainder) < 0) {
        divisor.doubleValue();
        ++shift;
    }
    weight.shiftLeft(shift);
    while (rhs.compare(remainder) <= 0) {
        shift = 0;
        while (remainder.compare(divisor) < 0) {
            divisor.halve();
            ++shift;
        }
        weight.shiftRight(shift);
        remainder -= divisor;
        *this += weight;
    }
    sign = sign != rhs.sign ? NEG : POS;
    return *this;
}

BigInt &BigInt::divide(const BigInt &lhs, const BigInt &rhs, BigInt &remainder) {
    if (lhs.isZero()) {
        remainder = BigInt(0U);
        *this = BigInt(0U);
    } else {
        if (!ptr) {
            ptr = new BigIntBody();
            ptr->addRef();
        } else if (ptr->refCount != 1) {
            BigInt tmp(new BigIntBody(*ptr));
            exchangeBody(tmp);
        }
        if (!remainder.ptr) {
            remainder.ptr = new BigIntBody();
            remainder.ptr->addRef();
        } else if (remainder.ptr->refCount != 1) {
            BigInt tmp(new BigIntBody(*remainder.ptr));
            remainder.exchangeBody(tmp);
        }
        ptr->divide(*lhs.ptr, *rhs.ptr, *remainder.ptr);
    }
    return *this;
}
