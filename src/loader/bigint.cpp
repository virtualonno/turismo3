#include "loader/bigint.h"

BigIntBody::~BigIntBody() {
    pdistd::free(data);
}

BigIntBody::BigIntBody(const unsigned char *bytes, unsigned int length)
    : len(0), cap(0), sign(POS), data(0) {
    reserve((length + 3) >> 2, true);
    unsigned int pos = 0;
    for (int i = length - 1; i >= 0; --i, ++pos)
        data[pos >> 2] |= (unsigned int)bytes[i] << ((pos & 3) << 3);
    len = cap;
    normalize();
}

BigIntBody &BigIntBody::operator=(const BigIntBody &other) {
    if (cap < other.len)
        reserve(other.len, false);
    sign = other.sign;
    len = other.len;
    memcpy(data, other.data, len * sizeof(*data));
    memset(data + len, 0, (cap - len) * sizeof(*data));
    return *this;
}

BigIntBody &BigIntBody::operator=(int value) {
    reserve(1, true);
    if (value == 0) {
        len = 0;
        data[0] = 0;
        sign = POS;
        return *this;
    }
    len = 1;
    if (value < 0) {
        sign = NEG;
        data[0] = -(unsigned int)value;
    } else {
        sign = POS;
        data[0] = value;
    }
    return *this;
}

int BigIntBody::compareMagnitude(const BigIntBody &rhs) const {
    if (len < rhs.len) return -1;
    if (len > rhs.len) return 1;
    for (int i = len - 1; i >= 0; --i) {
        if (data[i] < rhs.data[i]) return -1;
        if (data[i] > rhs.data[i]) return 1;
    }
    return 0;
}

int BigIntBody::compare(const BigIntBody &rhs) const {
    if (sign == rhs.sign) {
        int result = compareMagnitude(rhs);
        return sign ? -result : result;
    }
    if (sign) return -1;
    if (rhs.sign) return 1;
    return 0;
}

bool BigIntBody::equalMagnitude(const BigIntBody &rhs) const {
    if (len != rhs.len) return false;
    for (unsigned int i = 0; i < len; ++i)
        if (data[i] != rhs.data[i]) return false;
    return true;
}

bool BigIntBody::unequalMagnitude(const BigIntBody &rhs) const {
    if (len != rhs.len) return true;
    for (unsigned int i = 0; i < len; ++i)
        if (data[i] != rhs.data[i]) return true;
    return false;
}

template <class T>
static inline void exchange(T &a, T &b) {
    T tmp = a;
    a = b;
    b = tmp;
}

void BigIntBody::swap(BigIntBody &other) {
    exchange(len, other.len);
    exchange(cap, other.cap);
    exchange(sign, other.sign);
    exchange(data, other.data);
}

void BigIntBody::reserve(unsigned int need, bool zeroFill) {
    if (cap < need) {
        unsigned int size = 1;
        while (size < need)
            size <<= 1;
        unsigned int *words = (unsigned int *)pdistd::allocate(size * sizeof(*data));
        if (data) {
            memcpy(words, data, len * sizeof(*data));
            pdistd::free(data);
        }
        if (zeroFill)
            memset(words + len, 0, (size - len) * sizeof(*data));
        data = words;
        cap = size;
    }
}

void BigIntBody::setWord(unsigned int index, unsigned int value) {
    if (index < len) {
        data[index] = value;
        if (!value)
            normalize();
    } else if (value) {
        reserve(index + 1, true);
        data[index] = value;
        len = index + 1;
    }
}

unsigned int BigIntBody::bitLength() const {
    if (!len) return 0;
    for (int index = len - 1; index >= 0; --index) {
        unsigned int value = data[index];
        if (value) {
            for (int bit = 31; bit >= 0; --bit) {
                if ((value >> bit) & 1) {
                    unsigned int base = (unsigned int)index << 5;
                    ++base;
                    return bit + base;
                }
            }
        }
    }
    return 0;
}
