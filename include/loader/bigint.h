#ifndef LOADER_BIGINT_H
#define LOADER_BIGINT_H

#include "loader/heap.h"
#include <string.h>

struct BigIntEmptyBase {};
struct BigInt;

#ifdef __cplusplus
extern "C" {
#endif
BigInt modularInverse(const BigInt &a, const BigInt &n);
#ifdef __cplusplus
}
#endif

struct BigIntRefCounted : public BigIntEmptyBase {
    int refCount;

    BigIntRefCounted() : refCount(0) {}

    void onReference(int releasing);

    void addRef() {
        onReference(0);
        ++refCount;
    }
};

struct BigIntBody : public BigIntRefCounted {
    unsigned int len;
    unsigned int cap;
    enum Sign { POS = 0, NEG = 1 } sign;
    unsigned int *data;

    // The unsigned constructor always stores a single word, even for zero.
    BigIntBody(unsigned int value) : len(1), cap(0), sign(POS), data(0) {
        reserve(1, false);
        data[0] = value;
    }

    BigIntBody() : len(0), cap(0), sign(POS), data(0) {}

    BigIntBody(int val) {
        if (val != 0) {
            len = 1;
            cap = 0;
            sign = val < 0 ? NEG : POS;
            data = 0;
            reserve(1, false);
            if (sign) val = -val;
            data[0] = val;
        } else {
            len = 0;
            cap = 0;
            sign = POS;
            data = 0;
        }
    }

    BigIntBody(const BigIntBody &other) {
        len = other.len;
        sign = other.sign;
        cap = 0;
        data = 0;
        if (len != 0) {
            reserve(len, 0);
            memcpy(data, other.data, len * 4);
        }
    }

    BigIntBody(const unsigned char *bytes, unsigned int length);
    ~BigIntBody();
    BigIntBody &operator=(const BigIntBody &other);
    BigIntBody &operator=(int value);
    int compareMagnitude(const BigIntBody &rhs) const;
    int compare(const BigIntBody &rhs) const;
    bool equalMagnitude(const BigIntBody &rhs) const;
    bool unequalMagnitude(const BigIntBody &rhs) const;
    void swap(BigIntBody &other);
    void reserve(unsigned int need, bool zeroFill);
    unsigned int bitLength() const;
    void setWord(unsigned int index, unsigned int value);
    class WordRef {
        BigIntBody &body;
        unsigned int index;
    public:
        WordRef(BigIntBody &body, unsigned int index) : body(body), index(index) {}
        WordRef &operator=(unsigned int value) {
            body.setWord(index, value);
            return *this;
        }
    };
    WordRef operator[](unsigned int i) { return WordRef(*this, i); }
    unsigned int word(unsigned int index) const {
        return index < len ? data[index] : 0;
    }
    unsigned int bit(unsigned int i) const {
        unsigned int index = i >> 5;
        if (index >= len) return 0;
        return (data[index] >> (i & 31)) & 1;
    }
    void normalize() {
        while (len && !data[len - 1])
            --len;
    }
    BigIntBody &addMagnitude(const BigIntBody &rhs);
    BigIntBody &subtractMagnitude(const BigIntBody &rhs);
    BigIntBody &operator+=(const BigIntBody &rhs);
    BigIntBody &operator-=(const BigIntBody &rhs);
    BigIntBody &multiply(const BigIntBody &lhs, const BigIntBody &rhs, unsigned int bits);
    BigIntBody &divide(const BigIntBody &lhs, const BigIntBody &rhs, BigIntBody &remainder);
    BigIntBody &divide(const BigIntBody &rhs, BigIntBody &remainder);
    BigIntBody &multiply(const BigIntBody &lhs, const BigIntBody &rhs) {
        return multiply(lhs, rhs, lhs.bitLength() + rhs.bitLength());
    }
    void halve();
    void doubleValue();
    void shiftRight(unsigned int bits);
    void shiftLeft(unsigned int bits);

    void release() {
        onReference(1);
        if (--refCount <= 0) {
            delete this;
        }
    }

    int getSign() const {
        if (len != 0) {
            if (sign != POS)
                return -1;
            else
                return 1;
        }
        return 0;
    }

    void negate() {
        sign = (Sign)(sign ^ 1);
    }
};

struct BigInt : public BigIntEmptyBase {
    BigIntBody *ptr;

    BigInt() : ptr(0) {}

    BigInt(const unsigned char *bytes, unsigned int length) : ptr(new BigIntBody(bytes, length)) {
        if (ptr) ptr->addRef();
    }

    BigInt(unsigned int value) : ptr(new BigIntBody(value)) {
        if (ptr) ptr->addRef();
    }

    BigInt(int val) : ptr(new BigIntBody(val)) {
        if (ptr != 0)
            ptr->addRef();
    }

    BigInt(BigIntBody *p) : ptr(p) {
        if (ptr != 0)
            ptr->addRef();
    }

    BigInt(const BigInt &other) : ptr(other.ptr) {
        if (ptr != 0)
            ptr->addRef();
    }

    ~BigInt() {
        if (ptr != 0)
            ptr->release();
    }

    BigInt &operator=(const BigInt &other) {
        if (ptr != other.ptr) {
            if (ptr != 0)
                ptr->release();
            ptr = other.ptr;
            if (ptr != 0)
                ptr->addRef();
        }
        return *this;
    }

    void swap(BigInt &other);
    void exchangeBody(BigInt &other) {
        BigIntBody *old = ptr;
        ptr = other.ptr;
        other.ptr = old;
    }

    bool isZero() const {
        return ptr == 0 || ptr->len == 0;
    }

    int sign() const {
        if (ptr != 0)
            return ptr->getSign();
        return 0;
    }

    void detachUnique() {
        if (ptr->refCount != 1) {
            BigInt tmp(new BigIntBody(*ptr));
            swap(tmp);
        }
    }

    void detach() {
        if (ptr != 0)
            detachUnique();
    }

    BigInt &multiply(const BigInt &lhs, const BigInt &rhs);
    BigInt &multiply(const BigInt &lhs, const BigInt &rhs, unsigned int bits);
    BigInt &divide(const BigInt &lhs, const BigInt &rhs, BigInt &remainder);

    BigInt &operator%=(const BigInt &rhs) {
        if (!ptr) return *this;
        detach();
        BigIntBody(*ptr).divide(*rhs.ptr, *ptr);
        return *this;
    }

    BigInt operator%(const BigInt &rhs) const {
        return BigInt(*this) %= rhs;
    }

    BigInt &operator+=(const BigInt &rhs) {
        if (rhs.ptr != 0) {
            if (ptr == 0) {
                ptr = rhs.ptr;
                ptr->addRef();
            } else {
                detachUnique();
                *ptr += *rhs.ptr;
            }
        }
        return *this;
    }

    BigInt &operator-=(const BigInt &rhs) {
        if (rhs.ptr == 0)
            return *this;
        if (ptr == 0) {
            ptr = new BigIntBody(*rhs.ptr);
            ptr->addRef();
            ptr->negate();
        } else {
            detachUnique();
            *ptr -= *rhs.ptr;
        }
        return *this;
    }

    BigInt operator-(const BigInt &rhs) const {
        return BigInt(*this) -= rhs;
    }
};

inline BigInt operator*(const BigInt &lhs, const BigInt &rhs) {
    BigInt res;
    return res.multiply(lhs, rhs);
}

struct Montgomery {
    BigInt r;
    BigInt rInv;
    BigInt n;
    BigInt nPrime;
    BigInt tmp1;
    BigInt tmp2;
    int rBits;

    Montgomery(const BigInt &mod);
    ~Montgomery();
    void mul(BigInt &a, const BigInt &b);
    BigInt power(const BigInt &base, const BigInt &exponent);
};

BigInt modularPower(const BigInt &base, const BigInt &exponent, const BigInt &modulus);
void swap(BigInt &left, BigInt &right);

// Defined after its callers, so each object that counts references carries an
// out-of-line copy; the linker resolves every call to the first.
inline void BigIntRefCounted::onReference(int) {}

#endif
