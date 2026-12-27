#include "loader/bigint.h"

static inline bool isBodyZero(const BigIntBody *p) {
    return p == 0 || p->len == 0;
}

static inline int compareBigInt(const BigInt &lhs, const BigInt &rhs) {
    const BigIntBody *a = lhs.ptr;
    if (isBodyZero(a))
        return -rhs.sign();
    const BigIntBody *b = rhs.ptr;
    if (isBodyZero(b))
        return lhs.sign();
    return a->compare(*b);
}

static inline bool operator<(const BigInt &lhs, const BigInt &rhs) {
    return compareBigInt(lhs, rhs) < 0;
}

static inline bool operator<=(const BigInt &lhs, const BigInt &rhs) {
    return compareBigInt(lhs, rhs) <= 0;
}

static inline void shl1(BigInt &x) {
    if (!x.isZero()) {
        x.detach();
        x.ptr->doubleValue();
    }
}

static inline void shr(BigInt &x, int bits) {
    if (!x.isZero()) {
        x.detach();
        x.ptr->shiftRight(bits);
    }
}

Montgomery::~Montgomery() {}

Montgomery::Montgomery(const BigInt &mod)
    : r(1), rInv(), n(mod), nPrime(), tmp1(new BigIntBody(0)), tmp2(new BigIntBody(0)), rBits(0) {
    while (r < mod) {
        shl1(r);
        ++rBits;
    }
    rInv = modularInverse(r - n, n);
    nPrime = r - modularInverse(n, r);
}

void Montgomery::mul(BigInt &a, const BigInt &b) {
    tmp1.multiply(a, b, rBits * 2);
    tmp2.multiply(tmp1, nPrime, rBits);
    shr(a.multiply(tmp2, n, rBits * 2) += tmp1, rBits);
    if (n <= a) {
        a -= n;
    }
}

BigInt Montgomery::power(const BigInt &base, const BigInt &exponent) {
    BigInt result = r - n;
    BigInt factor = (base * r) % n;
    unsigned int bits = exponent.ptr->bitLength();
    unsigned int i = 0;
    for (;;) {
        if (exponent.ptr->bit(i))
            mul(result, factor);
        if (++i == bits)
            break;
        mul(factor, factor);
    }
    return (result * rInv) % n;
}

BigInt modularPower(const BigInt &base, const BigInt &exponent, const BigInt &modulus) {
    Montgomery context(modulus);
    return context.power(base, exponent);
}

void swap(BigInt &left, BigInt &right) {
    BigIntBody *tmp = left.ptr;
    left.ptr = right.ptr;
    right.ptr = tmp;
}
