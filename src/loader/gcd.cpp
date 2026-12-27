#include "loader/bigint.h"

BigInt gcd(const BigInt &lhs, const BigInt &rhs) {
    BigInt a(lhs);
    BigInt b(rhs);
    for (;;) {
        if (b.isZero())
            return a;
        a %= b;
        if (a.isZero())
            return b;
        b %= a;
    }
}

extern "C" BigInt modularInverse(const BigInt &a, const BigInt &n) {
    BigInt prevCoeff;
    BigInt coeff(1);
    BigInt dividend(n);
    BigInt divisor(a);
    BigInt q;
    BigInt r;

    dividend.detach();
    divisor.detach();

    while (!divisor.isZero()) {
        q.divide(dividend, divisor, r);
        dividend = divisor;
        divisor = r;
        r = coeff;
        coeff = prevCoeff - coeff * q;
        prevCoeff = r;
    }

    if (prevCoeff.sign() < 0) {
        prevCoeff += n;
    }
    return prevCoeff;
}

void BigInt::swap(BigInt &other) {
    BigIntBody *tmp = ptr;
    ptr = other.ptr;
    other.ptr = tmp;
}
