#include "core/system/pdistd_print_format.h"

namespace pdistd {

extern const unsigned long decimalPowers[634];

PrintFormatTargetBase::PrintFormatTargetBase() {}

PrintFormatTargetBase::~PrintFormatTargetBase() {}

int PrintFormatTargetBase::putChar(int) {
    return 0;
}

struct FormatParse {
    static int length(const char *text) {
        const char *end = text;
        while (*end) ++end;
        return end - text;
    }
    static int number(const char *s, const char **end) {
        int value = 0;
        int digit;
        while ((digit = (*s - '0') & 255) < 10) {
            ++s;
            value = value * 10 + digit;
        }
        *end = s;
        return value;
    }
};

extern const unsigned long integerPowers[20] __attribute__((aligned(64))) = {
    1UL,
    10UL,
    100UL,
    1000UL,
    10000UL,
    100000UL,
    1000000UL,
    10000000UL,
    100000000UL,
    1000000000UL,
    10000000000UL,
    100000000000UL,
    1000000000000UL,
    10000000000000UL,
    100000000000000UL,
    1000000000000000UL,
    10000000000000000UL,
    100000000000000000UL,
    1000000000000000000UL
};

extern const char digitSet[32] = {
    '0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'a', 'b', 'c', 'd', 'e', 'f',
    '0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'A', 'B', 'C', 'D', 'E', 'F'
};

// Each argument occupies one 64-bit EE register slot, even for %c and %hd.
template <class T>
static inline T nextArgument(char *&args)
{
    args += 8;
    const T *slot = reinterpret_cast<const T *>(args - 8);
    return *slot;
}

/* Format an EE argument list through pdistd::PrintFormatTargetBase. */
int PrintFormatTargetBase::vformat(const char *format, va_list arguments)
{
    char *args = (char *)arguments;
    enum { LEFT = 1, PLUS = 2, ZERO = 4, SPACE = 8, ALT = 16, GENERAL = 64 };
    enum { NORMAL, SHORT, LONG, LONG_LONG };
    enum { OCT, DEC, HEX };
    char buf[634];
    int count = 0;
    int ch, next;
#define PUT(c) { if (putChar(c) == -1) return -1; ++count; }
    for (;;) {
        ch = format[0];
        next = format[1];
        ++format;
        if (!ch) break;
        if (ch != '%') {
            PUT(ch);
            continue;
        }
        if (next == '%') {
            PUT('%');
            ++format;
            continue;
        }
        const char *start = format;
        int flags = 0, width = 0, precision = -1, size = NORMAL;
        for (; ; ++format) {
            ch = *format;
            switch (ch) {
            case '-': flags |= LEFT; continue;
            case '+': flags |= PLUS; continue;
            case '0': flags |= ZERO; continue;
            case ' ': flags |= SPACE; continue;
            case '#': flags |= ALT; continue;
            }
            if (ch >= '0' && ch <= '9') {
                width = FormatParse::number(format, &format);
                ch = *format;
            } else if (ch == '*') {
                width = nextArgument<int>(args);
                if (width < 0) {
                    width = -width;
                    flags |= PLUS;
                }
                ch = *++format;
            }
            break;
        }
        if (ch == '.') {
            ch = *++format;
            if (ch >= '0' && ch <= '9')
                precision = FormatParse::number(format, &format);
            else if (ch == '*') {
                precision = nextArgument<int>(args);
                ++format;
            }
            if (precision < 0) precision = 0;
            ch = *format;
        }
        if (ch == 'L') {
            size = LONG_LONG;
            ch = *++format;
        } else if (ch == 'h') {
            size = SHORT;
            ch = *++format;
        } else if (ch == 'l') {
            size = LONG;
            ch = *++format;
            if (ch == 'l') {
                size = LONG_LONG;
                ch = *++format;
            }
        }
        ++format;
        int sign = 0, prefix = 0;
        int fixed = 0;
        int radix, length, spaces, zeroes, exponent, signLen, prefixLen, tail;
        char *text;
        int expChar;
        long n;
        unsigned long value;
        int pad, total, digit;
        char *end, *p;
        switch (ch) {
        case 'c':
            PUT((char)nextArgument<int>(args));
            break;
        case 's': {
            text = nextArgument<char *>(args);
            if (!text) text = "(null)";
            end = text;
            length = FormatParse::length(end);
            if (precision >= 0 && length > precision) length = precision;
            spaces = 0;
            signLen = 0;
            prefixLen = 0;
            zeroes = 0;
            tail = 0;
            goto output;
        }
        case 'o':
            if (flags & ALT) prefix = ('0' << 8) | 1;
            radix = OCT;
            goto integer;
        case 'p':
            ch = 'x';
            size = NORMAL;
            flags |= ALT;
        case 'x': case 'X':
            if (flags & ALT) prefix = (ch << 16) | ('0' << 8) | 2;
            radix = HEX;
            goto integer;
        case 't':
            /* Insert a decimal point in the signed integer digits. */
            fixed = 1;
        case 'd': case 'i':
            sign = -1;
        case 'u':
            radix = DEC;
        integer: {
            if (size == NORMAL) {
                n = nextArgument<int>(args);
                value = n & 0xffffffffUL;
            } else if (size == LONG || size == LONG_LONG) {
                n = nextArgument<long>(args);
                value = n;
            } else if (size == SHORT) {
                n = nextArgument<short>(args);
                value = n & 0xffff;
            } else {
                n = 0;
                value = 0;
            }
            if (sign < 0) {
                sign = (flags & SPACE) ? ' ' : 0;
                if (flags & PLUS) sign = '+';
                if (n < 0) {
                    value = -n;
                    sign = '-';
                }
            }
            length = 0;
            const char *digits;
            switch (radix) {
            case OCT:
                digits = digitSet;
                ch = 7;
                pad = 3;
                goto convert;
            case HEX:
                digits = ch == 'X' ? digitSet + 16 : digitSet;
                ch = 15;
                pad = 4;
            convert: {
                p = buf + sizeof(buf) - 1;
                end = p;
                do {
                    *p-- = digits[(int)value & ch];
                    value >>= pad;
                } while (value);
                length = end - p;
                break;
            }
            case DEC: {
                end = buf + sizeof(buf);
                for (pad = 1; pad < 19; ++pad) {
                    if (value < integerPowers[pad]) break;
                }
                length = pad;
                char *point = 0;
                if (fixed) {
                    length = 0;
                    point = end - precision - 1;
                    if (pad < precision) length = precision;
                    else length = pad;
                    ++length;
                    precision = -1;
                }
                p = end - length;
                pad = length - fixed;
                for (--pad; pad >= 0; --pad) {
                    unsigned long power = integerPowers[pad];
                    digit = 0;
                    while (value >= power) {
                        value -= power;
                        ++digit;
                    }
                    if (p == point) *p++ = '.';
                    *p++ = '0' + digit;
                }
                break;
            }
            }
            text = buf + sizeof(buf) - length;
            zeroes = length < precision ? precision - length : 0;
            tail = 0;
            prefixLen = prefix & 255;
            spaces = 0;
            signLen = 0;
            if (sign) ++signLen;
        }
        output: {
            total = (signLen + zeroes) + (length + prefixLen);
            if (total < width) {
                pad = width - total;
                if (flags & ZERO) zeroes += pad;
                else if (flags & LEFT) tail += pad;
                else spaces += pad;
            }
            while (spaces > 0) { PUT(' '); --spaces; }
            if (sign) PUT(sign);
            pad = 0;
            while (pad++ < prefixLen) PUT(prefix >> (pad << 3));
            while (zeroes > 0) { PUT('0'); --zeroes; }
            while (length > 0) { PUT(*text++); --length; }
            while (tail > 0) { PUT(' '); --tail; }
            break;
        }
        case 'e': case 'E':
            expChar = ch;
            goto defaultPrecision;
        case 'f': case 'F':
            expChar = 0;
        defaultPrecision:
            if (precision < 0) precision = 6;
            goto floating;
        case 'g': case 'G':
            if (precision < 1) precision = 1;
            flags |= GENERAL;
            expChar = -1;
        floating: {
            if (ch != 'F') {
                value = nextArgument<unsigned long>(args);
                n = value;
            } else {
                /* %F takes a float's bits from an int slot and widens them to a
                   double's bits. The shift lines up exponent and fraction, and
                   0x380 is the difference between the exponent biases. A negative
                   float's sign fills bits 60 to 63; adding 0xc80 instead leaves
                   only bit 63. The zero test reads bits 21 to 30, not the
                   exponent's 23 to 30, so the larger subnormals pass it and come
                   out with a wrong value. docs/loader-instruction-witnesses.md says
                   why these steps are inferred to be hand-written. */
                long signMask, bias, fraction, negativeBias, nonzero;
                n = nextArgument<int>(args);
                __asm__ volatile("li %0, 0x380\n\t"
                                 "li %1, 0xc80" : "=&r"(bias), "=&r"(negativeBias));
                __asm__ volatile("dsll32 %0, %0, 20\n\t"
                                 "dsll32 %1, %1, 20" : "+&r"(bias), "+&r"(negativeBias));
                __asm__ volatile("sra %0, %1, 31" : "=r"(signMask) : "r"(n));
                __asm__ volatile("dsll %0, %1, 29" : "=r"(fraction) : "r"(n));
                __asm__ volatile("movn %0, %1, %2"
                                 : "+r"(bias) : "r"(negativeBias), "r"(signMask));
                __asm__ volatile("lui %0, 0x7fe0" : "=r"(nonzero));
                __asm__ volatile("daddu %0, %0, %1" : "+r"(fraction) : "r"(bias));
                __asm__ volatile("and %1, %0, %1\n\t"
                                 "move %0, $0\n\t"
                                 "movn %0, %2, %1"
                                 : "+&r"(n), "+&r"(nonzero) : "r"(fraction));
                value = n;
            }
            sign = (flags & SPACE) ? ' ' : 0;
            if (flags & PLUS) sign = '+';
            if (n < 0) {
                value = (unsigned long)n << 1;
                value >>= 1;
                sign = '-';
            }
            exponent = 0;
            if (value) {
                int low = 0, high = 633;
                int mid = (low + high) >> 1;
                unsigned long power = decimalPowers[mid];
                while (value != power && low != mid) {
                    if (value < power) high = mid;
                    else low = mid;
                    mid = (low + high) >> 1;
                    power = decimalPowers[mid];
                }
                exponent = mid - 324;
            }
            int places = precision + 1;
            int digits;
            if (expChar < 0) {
                expChar = ch - 2;
                if (exponent >= -4 && exponent < precision) expChar = 0;
            }
            digits = places;
            int point = 1;
            if (!expChar) {
                if (exponent < 0) exponent = 0;
                point = exponent + 1;
                digits += exponent;
            }
            const unsigned long implicit = 1UL << 52;
            int scale = (value >> 52) & 2047;
            unsigned long bits = value & (implicit - 1);
            if (scale) bits |= implicit;
            unsigned long fraction = bits;
            total = exponent + 324;
            if (digits > total) digits = total;
            int significant = 0;
            pad = 0;
            while (digits > 0) {
                unsigned long packed = decimalPowers[total];
                int unitScale = (packed >> 52) & 2047;
                unsigned long unit = packed & (implicit - 1);
                if (unitScale) unit |= implicit;
                length = scale - unitScale;
                digit = 0;
                if (length >= 0) {
                    fraction <<= length;
                    scale -= length;
                    while (fraction >= unit) {
                        fraction -= unit;
                        ++digit;
                    }
                    if (fraction) {
                        while (fraction < implicit) {
                            fraction <<= 1;
                            --scale;
                        }
                    }
                }
                if (pad == point) {
                    significant = pad;
                    buf[pad++] = '.';
                }
                buf[pad++] = '0' + digit;
                if (digit) significant = pad;
                --total;
                --digits;
            }
            spaces = 0;
            signLen = 0;
            if (sign) ++signLen;
            zeroes = 0;
            int trailing, expLen;
            if (!expChar) {
                if (precision || (flags & ALT)) {
                    if (point == significant) ++significant;
                }
                int places = precision + 2;
                ch = exponent + places;
                expLen = 0;
                trailing = ch - significant;
            } else {
                trailing = 0;
                if (!(flags & GENERAL)) {
                    ch = precision + 2;
                    trailing = ch - significant;
                }
                else if ((flags & ALT) && significant == 1) ++significant;
                expLen = 4;
                if (exponent < -99 || exponent > 99) expLen = 5;
            }
            total = (signLen + trailing) + (expLen + significant);
            tail = 0;
            if (total < width) {
                pad = width - total;
                if (flags & ZERO) zeroes += pad;
                else if (flags & LEFT) tail += pad;
                else spaces += pad;
            }
            while (spaces > 0) { PUT(' '); --spaces; }
            if (sign) PUT(sign);
            while (zeroes > 0) { PUT('0'); --zeroes; }
            text = buf;
            while (significant > 0) { PUT(*text++); --significant; }
            while (trailing > 0) { PUT('0'); --trailing; }
            if (expChar) {
                if (putChar(expChar) == -1) return -1;
                /* The count includes the exponent sign, but it isn't sent to putChar. */
                int magnitude = exponent;
                sign = '+';
                if (magnitude < 0) {
                    sign = '-';
                    magnitude = -magnitude;
                }
                digit = magnitude / 100;
                magnitude %= 100;
                if (digit) PUT('0' + digit);
                digit = magnitude / 10;
                magnitude %= 10;
                if (putChar('0' + digit) == -1) return -1;
                if (putChar('0' + magnitude) == -1) return -1;
                count += 4;
            }
            while (tail > 0) { PUT(' '); --tail; }
            break;
        }
        default:
            format = start;
            break;
        }
    }
#undef PUT
    return count;
}

} // namespace pdistd

int haltDebugger();
extern "C" int raise(int);

// Nothing in CORE reads these two pointers to the debugger traps.
int (*debugBreak1)() = haltDebugger;
int (*debugBreak2)(int) = raise;
