#include <string.h>

// Little-endian integer view. In-place operations retain the destination width.
struct ByteInteger {
    unsigned char *digits;
    unsigned size;

    unsigned lowWord() const;
    ByteInteger &shiftLeft();
    ByteInteger &shiftRight();
    ByteInteger &operator+=(const ByteInteger &);
    ByteInteger &operator-=(const ByteInteger &);
    int compare(const ByteInteger &) const;
    int isZero() const;
    ByteInteger &divide(const ByteInteger &, const ByteInteger &, ByteInteger &);
    unsigned takeDecimalDigit();
    int operator==(const ByteInteger &) const;
    int operator!=(const ByteInteger &) const;
    void setLowWord(unsigned value) {
        digits[0] = value;
        digits[1] = value >> 8;
        digits[2] = value >> 16;
        digits[3] = value >> 24;
    }
    int operator<(const ByteInteger &other) const { return compare(other) < 0; }
    int operator<=(const ByteInteger &other) const { return compare(other) <= 0; }
    unsigned char byteAt(unsigned i) const { if (i >= size) return 0; return digits[i]; }
};

// Replaces the masked bits; the value is already in position.
static inline void mergeBits(unsigned char &target, unsigned value, unsigned char mask) {
    target = value | (target & ~mask);
}

unsigned ByteInteger::lowWord() const {
    unsigned result = 0;
    for (int i = size - 1; i >= 0; --i) result = (result << 8) | digits[i];
    return result;
}

ByteInteger &ByteInteger::shiftLeft() {
    unsigned carry = 0;
    if (!size) return *this;
    for (unsigned i = 0; i < size; ++i) {
        unsigned digit = digits[i];
        digits[i] = carry | (digit << 1);
        carry = digit >> 7;
    }
    return *this;
}

ByteInteger &ByteInteger::shiftRight() {
    if (!size) return *this;
    unsigned carry = 0;
    for (int i = size - 1; i >= 0; --i) {
        unsigned digit = digits[i];
        digits[i] = carry | (digit >> 1);
        carry = (digit << 7) & 128;
    }
    return *this;
}

ByteInteger &ByteInteger::operator+=(const ByteInteger &other) {
    unsigned carry = 0;
    for (unsigned i = 0; i < size; ++i) {
        unsigned sum = carry + digits[i] + other.digits[i];
        digits[i] = sum;
        carry = sum >> 8;
    }
    return *this;
}

ByteInteger &ByteInteger::operator-=(const ByteInteger &other) {
    unsigned char borrow = 0;
    for (unsigned i = 0; i < size; ++i) {
        unsigned char sub = other.digits[i];
        sub += borrow;
        if (sub < borrow) continue;
        unsigned char old = digits[i];
        unsigned char result = old - sub;
        digits[i] = result;
        borrow = result > old;
    }
    return *this;
}

int ByteInteger::compare(const ByteInteger &other) const {
    unsigned length = size < other.size ? other.size : size;
    for (int i = length - 1; i >= 0; --i) {
        unsigned char a = byteAt(i), b = other.byteAt(i);
        if (a < b) return -1;
        if (a > b) return 1;
    }
    return 0;
}

int ByteInteger::operator==(const ByteInteger &other) const {
    unsigned length = size < other.size ? other.size : size;
    for (unsigned i = 0; i < length; ++i)
        if (byteAt(i) != other.byteAt(i)) return 0;
    return 1;
}

int ByteInteger::operator!=(const ByteInteger &other) const {
    unsigned length = size < other.size ? other.size : size;
    for (unsigned i = 0; i < length; ++i)
        if (byteAt(i) != other.byteAt(i)) return 1;
    return 0;
}

// Binary long division; this receives the quotient. The working values carry
// one extra byte so that the scaled divisor can pass the dividend.
ByteInteger &ByteInteger::divide(const ByteInteger &dividend, const ByteInteger &divisor,
                                 ByteInteger &remainder) {
    unsigned count = size;
    unsigned extended = count + 1;

    ByteInteger scaled;
    scaled.digits = (unsigned char *)__builtin_alloca(extended);
    scaled.size = extended;
    memset(scaled.digits, 0, extended);
    memcpy(scaled.digits, divisor.digits, count);

    ByteInteger place;
    place.digits = (unsigned char *)__builtin_alloca(extended);
    place.size = extended;
    memset(place.digits, 0, extended);
    place.digits[0] = 1;

    ByteInteger rest;
    rest.digits = (unsigned char *)__builtin_alloca(extended);
    rest.size = extended;
    memset(rest.digits, 0, extended);
    memcpy(rest.digits, dividend.digits, count);

    ByteInteger quotient;
    quotient.digits = (unsigned char *)__builtin_alloca(extended);
    quotient.size = extended;
    memset(quotient.digits, 0, extended);

    while (scaled < rest) {
        scaled.shiftLeft();
        place.shiftLeft();
    }
    while (divisor <= rest) {
        while (rest < scaled) {
            scaled.shiftRight();
            place.shiftRight();
        }
        rest -= scaled;
        quotient += place;
    }
    memcpy(digits, quotient.digits, size);
    memcpy(remainder.digits, rest.digits, remainder.size);
    return *this;
}

int ByteInteger::isZero() const {
    if (!size) return 1;
    for (unsigned i = 0; i < size; ++i)
        if (digits[i]) return 0;
    return 1;
}

unsigned char packedByte(const unsigned char *data, unsigned offset) {
    unsigned bit = offset & 7;
    unsigned index = offset >> 3;
    if (!bit) return data[index];
    const unsigned char *p = data + index;
    unsigned shift = 8 - bit;
    unsigned char low = 255U << bit;
    unsigned char high = 255U >> shift;
    return ((p[0] & low) >> bit) | ((p[1] & high) << shift);
}

unsigned packedField(const unsigned char *data, unsigned offset, unsigned size) {
    unsigned value = 0, shift = 0;
    while (size >= 8) {
        value |= (unsigned)packedByte(data, offset) << shift;
        offset += 8;
        size -= 8;
        shift += 8;
    }
    if (size) {
        unsigned char tail = packedByte(data, offset) & ((1U << size) - 1);
        value |= (unsigned)tail << shift;
    }
    return value;
}

void storePackedByte(unsigned char *data, unsigned offset, unsigned char value) {
    unsigned bit = offset & 7;
    unsigned index = offset >> 3;
    if (!bit) {
        data[index] = value;
        return;
    }
    unsigned char *p = data + index;
    unsigned shift = 8 - bit;
    unsigned char low = 255U << bit;
    unsigned char high = 255U >> shift;
    p[0] = (value << bit) | (p[0] & ~low);
    p[1] = (value >> shift) | (p[1] & ~high);
}

void storePackedField(unsigned char *data, unsigned offset, unsigned value, unsigned size) {
    if (size < 32) value &= (1U << size) - 1;
    while (size >= 8) {
        storePackedByte(data, offset, value);
        value >>= 8;
        offset += 8;
        size -= 8;
    }
    if (size) {
        unsigned bit = offset & 7;
        unsigned index = offset >> 3;
        if (!bit) {
            unsigned char mask = (1U << size) - 1;
            data[index] = (data[index] & ~mask) | (value & mask);
        } else {
            unsigned char *p = data + index;
            unsigned shift = 8 - bit;
            unsigned char mask = (1U << size) - 1;
            mergeBits(p[0], value << bit, mask << bit);
            mergeBits(p[1], value >> shift, mask >> shift);
        }
    }
}

unsigned ByteInteger::takeDecimalDigit() {
    unsigned radix = 10;
    ByteInteger dividend, ten, digit;
    dividend.size = size;
    ten.size = size;
    dividend.digits = (unsigned char *)__builtin_alloca(size);
    digit.size = size;
    ten.digits = (unsigned char *)__builtin_alloca(size);
    digit.digits = (unsigned char *)__builtin_alloca(size);
    memset(ten.digits, 0, size);
    ten.setLowWord(radix);
    memcpy(dividend.digits, digits, dividend.size);
    divide(dividend, ten, digit);
    return digit.lowWord();
}

void reverseField(char *first, char *last) {
    while (first < last) {
        char tmp = *first;
        *first++ = *last;
        *last-- = tmp;
    }
}

// Returns the digit count. Digits beyond capacity wrap, leaving the low-order ones.
int formatDecimal(char *text, unsigned capacity, const unsigned char *data, unsigned size, int fill) {
    ByteInteger value;
    value.digits = (unsigned char *)__builtin_alloca(size);
    value.size = size;
    memcpy(value.digits, data, size);
    unsigned index = 0;
    unsigned count = 0;
    while (!value.isZero()) {
        ++count;
        text[index++] = value.takeDecimalDigit() + '0';
        if (index >= capacity) index = 0;
    }
    if (capacity < count) {
        reverseField(text, text + index - 1);
        reverseField(text + index, text + capacity - 1);
    } else if (fill >= 0) {
        memset(text + count, fill, capacity - count);
        reverseField(text, text + capacity - 1);
        count = capacity;
    } else {
        reverseField(text, text + count - 1);
    }
    return count;
}

extern "C" void coreEmptyHookEight(void) {
}

int sameField(const void *a, unsigned len, const void *b, unsigned otherLen) {
    if (len != otherLen) return 0;
    return memcmp(a, b, len) == 0;
}
