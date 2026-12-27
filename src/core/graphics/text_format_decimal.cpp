#include <string.h>
#include <stdio.h>
#include <stdarg.h>

/* An alternate hex prefix includes the leading zero shared with octal.
 * Base 17 selects upper case. A digitless zero with zero precision emits
 * only spaces, even if a sign or alternate prefix was requested. */
extern "C" int putPaddedNumber(int (*emit)(int), int flags, int width, int precision,
                              char sign, const char *digits, int length, int base)
{
    char prefix[3];
    int right = 0, prefixLength = 0, left = 0;
    int zeros;
    int i, count;

    if (width < 0) width = 0;
    if (precision < 0) precision = 1;
    if (base <= 10) {
        if (sign != '-' && (flags & 2)) sign = '+';
        if (sign) prefix[prefixLength++] = sign;
    }
    if (flags & 16) {
        if (base >= 8) prefix[prefixLength++] = '0';
        if (base >= 16) prefix[prefixLength++] = base & 1 ? 'X' : 'x';
    }
    zeros = precision - length;
    if (zeros < 0) zeros = 0;
    if (!(length | zeros)) {
        left = width;
        prefixLength = 0;
    } else {
        i = width - (prefixLength + length) - zeros;
        if (i < 0) {
            zeros += i;
            if (zeros <= 0) zeros = !length;
        } else if ((flags & 1) == 0) {
            if (flags & 4) zeros += i;
            else left = i;
        } else right = i;
    }
    count = 0;
    for (i = 0; i < left; ) {
        if (emit(' ') < 0) return -1;
        ++i;
        ++count;
    }
    for (i = 0; i < prefixLength; ) {
        if (emit(prefix[i]) < 0) return -1;
        ++i;
        ++count;
    }
    for (i = 0; i < zeros; ) {
        if (emit('0') < 0) return -1;
        ++i;
        ++count;
    }
    for (i = 0; i < length; ) {
        if (emit(digits[i]) < 0) return -1;
        ++i;
        ++count;
    }
    for (i = 0; i < right; ) {
        if (emit(' ') < 0) return -1;
        ++i;
        ++count;
    }
    return count;
}

/* The nineteen descending powers of ten also serve fixed-point output. */
extern unsigned long decimalDivisors[19];

int putDecimal(int (*emit)(int), int flags, int width, int precision,
               unsigned long value, int sign, int fixedPoint)
{
    char digits[20];
    int point;
    if (!fixedPoint || precision < 0) point = 19;
    else {
        point = 18 - precision;
        if (point < 0) point = 19;
    }
    int started = 0;
    int length = 0;
    for (int i = 0; i < 19; ++i) {
        unsigned long divisor = decimalDivisors[i];
        int digit = 0;
        while (value >= divisor) {
            value -= divisor;
            ++digit;
        }
        int c = '0' + digit;
        if (started || digit || i == point) {
            if (i == point) {
                digits[length++] = c;
                c = '.';
            }
            started = 1;
            digits[length++] = c;
        }
    }
    return putPaddedNumber(emit, flags, width, precision, sign, digits, length, 10);
}

int putOctal(int (*emit)(int), int flags, int width, int precision,
                unsigned long value, char sign)
{
    char buffer[24];
    int length = 1;
    int started = 0;
    int shift;

    buffer[0] = sign;
    for (shift = 63; shift >= 0; shift -= 3) {
        int digit = (value >> shift) & 7;
        if (started || digit) {
            buffer[length++] = '0' + digit;
            started = 1;
        }
    }
    return putPaddedNumber(emit, flags, width, precision, buffer[0], buffer + 1,
                       length - 1, 8);
}

int putHex(int (*emit)(int), int flags, int width, int precision,
                unsigned long value, int format)
{
    char buffer[24];
    int length = 0;
    const char *digits = format == 'x' ? "0123456789abcdef" : "0123456789ABCDEF";
    int started = 0;
    int shift;

    for (shift = 60; shift >= 0; shift -= 4) {
        int digit = (value >> shift) & 15;
        if (started || digit) {
            started = 1;
            buffer[length++] = digits[digit];
        }
    }
    return putPaddedNumber(emit, flags, width, precision, 0, buffer, length,
                       format == 'X' ? 17 : 16);
}

unsigned int parseDecimalDigits(const char **format) {
    const char *p = *format;
    int c = *p;
    unsigned int value = 0;
    while (c >= '0' && c <= '9') {
        unsigned int scaled = value * 10 - '0';
        value = scaled + c;
        c = *++p;
    }
    *format = p;
    return value;
}
int putPaddedString(int (*put)(int), int flags, int width, int precision, const char *str);

int formatText(int (*put)(int), const char *str, va_list args) {
    const unsigned char *format = (const unsigned char *)str;
    int count = 0;
    int c;
    while ((c = *format++) != 0) {
        if (c != '%' || *format == '%') {
            if (c == '%') ++format;
            else if (c & 128) {
                c = (c << 8) + *format++;
                ++count;
            }
            if (put(c)) return -1;
            ++count;
            continue;
        }

        const unsigned char *start = format;
        int flags = 0;
        goto checkFlags;
    nextFlag:
        ++format;
    checkFlags:
        c = *format;
        switch (c) {
        case '-': flags |= 1; goto nextFlag;
        case '+': flags |= 2; goto nextFlag;
        case '0': flags |= 4; goto nextFlag;
        case ' ': flags |= 8; goto nextFlag;
        case '#': flags |= 16; goto nextFlag;
        }

        int width = -1;
        if ((unsigned)(c - '0') < 10) {
            width = parseDecimalDigits((const char **)&format);
            c = *format;
        } else if (c == '*') {
            ++format;
            width = va_arg(args, int);
            c = *format;
        }
        int precision = -1;
        if (c == '.') {
            ++format;
            c = *format;
            if ((unsigned)(c - '0') < 10) precision = parseDecimalDigits((const char **)&format);
            else if (c == '*') {
                // The original assigns the .* argument to width, not precision.
                width = va_arg(args, int);
                ++format;
            }
        }

        int size;
        switch (*format++) {
        case 'h': size = 1; break;
        case 'l': size = 2; break;
        case 'L': size = 3; break;
        default: size = 0; --format; break;
        }
        c = *format++;
        int result;
        switch (c) {
        case 'd': case 'i': case 'u': case 'o': case 'x': case 'X': case 't': {
            long value;
            unsigned long magnitude;
            switch (size) {
            default:
                value = va_arg(args, int);
                magnitude = value & 0xffffffffUL;
                break;
            case 1:
                value = (short)va_arg(args, int);
                magnitude = value & 0xffff;
                break;
            case 3:
                magnitude = va_arg(args, unsigned long);
                value = magnitude;
                break;
            }
            int sign = 0;
            if (value < 0 && (c == 'd' || c == 'i' || c == 't')) {
                magnitude = -(unsigned long)value;
                sign = '-';
            }
            // %t is fixed point; %i shares the octal writer.
            switch (c) {
            case 'd': case 'u': result = putDecimal(put, flags, width, precision, magnitude, sign, 0); break;
            case 't': result = putDecimal(put, flags, width, precision, magnitude, sign, 1); break;
            case 'i': case 'o': result = putOctal(put, flags, width, precision, magnitude, sign); break;
            case 'X': case 'x': result = putHex(put, flags, width, precision, magnitude, c); break;
            default: result = 0; break;
            }
            if (result < 0) return -1;
            count += result;
            break;
        }
        case 'f': case 'e': case 'E': case 'g': case 'G':
            // These conversions consume an argument but produce no output.
            if (size < 2) (void)va_arg(args, double);
            else if (size < 3) (void)va_arg(args, double);
            else (void)va_arg(args, long double);
            break;
        case 'c':
            if (put((char)va_arg(args, int)) < 0) return -1;
            break;
        case 's':
            if (putPaddedString(put, flags, width, precision, va_arg(args, const char *)) < 0) return -1;
            break;
        case 'p': case 'n':
            (void)va_arg(args, void *);
            break;
        default: format = start; break;
        }
    }
    return count;
}

unsigned long decimalDivisors[19] = {
    1000000000000000000UL, 100000000000000000UL, 10000000000000000UL,
    1000000000000000UL,    100000000000000UL,    10000000000000UL,
    1000000000000UL,       100000000000UL,       10000000000UL,
    1000000000UL,          100000000UL,          10000000UL,
    1000000UL,             100000UL,             10000UL,
    1000UL,                100UL,                10UL,
    1UL,
};
