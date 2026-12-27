#include "loader/bigint.h"

BigIntBody &BigIntBody::multiply(const BigIntBody &lhs, const BigIntBody &rhs, unsigned int bits) {
    unsigned int size = (bits + 31) >> 5;
    reserve(size, false);
    memset(data, 0, cap * sizeof(*data));
    unsigned int count = size < lhs.len ? size : lhs.len;
    for (unsigned int i = 0; i < count; ++i) {
        unsigned int carry = 0;
        unsigned long long factor = lhs.data[i];
        unsigned int end = size < i + rhs.len ? size : i + rhs.len;
        unsigned int j = i;
        for (; j < end; ++j) {
            unsigned long long sum = carry + (unsigned long long)data[j] + factor * rhs.data[j - i];
            data[j] = sum;
            carry = (long long)sum >> 32;
        }
        for (; carry && j < size; ++j) {
            long long sum = data[j] + (long long)carry;
            data[j] = sum;
            carry = sum >> 32;
        }
    }
    if (bits & 31)
        data[size - 1] &= (1U << (bits & 31)) - 1;
    while (size && !data[size - 1])
        --size;
    len = size;
    sign = lhs.sign == rhs.sign ? POS : NEG;
    return *this;
}

BigInt &BigInt::multiply(const BigInt &lhs, const BigInt &rhs) {
    if (lhs.isZero() || rhs.isZero()) {
        if (ptr) *ptr = 0;
    } else {
        if (!ptr) {
            ptr = new BigIntBody();
            ptr->addRef();
        } else if (ptr->refCount != 1) {
            BigInt tmp(new BigIntBody());
            exchangeBody(tmp);
        }
        ptr->multiply(*lhs.ptr, *rhs.ptr);
    }
    return *this;
}

BigInt &BigInt::multiply(const BigInt &lhs, const BigInt &rhs, unsigned int bits) {
    if (lhs.isZero() || rhs.isZero()) {
        if (ptr) *ptr = 0;
    } else {
        if (!ptr) {
            ptr = new BigIntBody();
            ptr->addRef();
        } else if (ptr->refCount != 1) {
            BigInt tmp(new BigIntBody());
            exchangeBody(tmp);
        }
        ptr->multiply(*lhs.ptr, *rhs.ptr, bits);
    }
    return *this;
}
