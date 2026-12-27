/* PlayStation 2 EE kernel library (libkernl:kprintf). */
#include <eekernel.h>
#include <stdarg.h>

extern void kputs(unsigned int);
void kprintf(const char *fmt, ...);

static int count = 0;
static char linebuf[128];

static int kputchar(int ch)
{
    while (*(volatile unsigned int *)0x1000f130 & 0x8000)
        ;
    *(volatile unsigned char *)0x1000f180 = ch;
    return ch;
}

static void deci2Putchar(int ch)
{
    if (count >= 126) {
        linebuf[127] = 0;
        count = 0;
        kputs((unsigned int)linebuf);
    }
    if (ch == '\n') {
        linebuf[count++] = ch;
        linebuf[count] = 0;
        count = 0;
        kputs((unsigned int)linebuf);
    } else {
        linebuf[count++] = ch;
    }
}

static void serialPutchar(int ch)
{
    if (ch == '\n') {
        kputchar('\r');
        kputchar('\n');
    } else {
        kputchar(ch);
    }
}

static void (*_putchar)(int) = serialPutchar;

static int ftoi(unsigned long bits)
{
    long exponent = (long)((bits << 1) >> 53);
    exponent -= 1075;
    if (exponent < -53)
        return 0;
    if (exponent > 12)
        return 9999;
    bits = (bits << 12) >> 12;
    bits |= 1UL << 52;
    if (exponent < 0) {
        exponent = -exponent;
        bits >>= exponent - 2;
        if ((bits & 3) == 3)
            bits = (bits >> 2) + 1;
        else
            bits >>= 2;
    } else {
        bits <<= exponent;
    }
    return (int)bits;
}


static void printfloat(double value)
{
    int digits;
    int exponent = 0;

    if (value < 0.0) {
        value = 0.0 - value;
        _putchar('-');
    }
    if (value < 0.1) {
        while (value < 0.1) {
            value *= 10.0;
            --exponent;
        }
    } else if (value >= 1.0) {
        while (value >= 1.0) {
            value /= 10.0;
            ++exponent;
        }
    }
    digits = ftoi(value * 1000000.0);
    kprintf("0.%d", digits);
    if (exponent >= 0)
        kprintf("e+%d", exponent);
    else
        kprintf("e%d", exponent);
}

void _printf(const char *fmt, long *args)
{
    char buf[32], *p, *pad;
    long n;
    unsigned long u;
    int length;

    for (; *fmt; fmt++) {
        pad = 0;
        length = 0;
        if (*fmt == '%') {
modifier:
            switch (*++fmt) {
            case '0': {
                int first = fmt[1] - '0';
                int second = fmt[2];
                if ((unsigned char)first < 10) {
                    int width;
                    if ((unsigned)(second - '0') < 10) {
                        width = first * 10 + (second - '0');
                        fmt += 2;
                        if (width > 31)
                            width = 31;
                    } else {
                        width = first;
                        fmt++;
                    }
                    pad = &buf[31 - width];
                    while (width > 0) {
                        buf[31 - width] = '0';
                        width--;
                    }
                }
                goto modifier;
            }
            case 'l':
                length = 'l';
                goto modifier;
            case 'h':
                length = 'h';
                goto modifier;
            case 'o':
                if (length == 'l')
                    u = *(unsigned long *)(++args - 1);
                else if (length == 'h')
                    u = *(unsigned short *)(++args - 1);
                else
                    u = *(unsigned int *)(++args - 1);
                p = buf + 31;
                *p = 0;
                if (!u)
                    *--p = '0';
                else {
                    while (u) {
                        *--p = (u & 7) + '0';
                        u >>= 3;
                    }
                }
                if (pad && pad < p)
                    p = pad;
                while (*p)
                    _putchar(*p++);
                break;
            case 'x':
                if (length == 'l')
                    u = *(unsigned long *)(++args - 1);
                else if (length == 'h')
                    u = *(unsigned short *)(++args - 1);
                else
                    u = *(unsigned int *)(++args - 1);
                p = buf + 31;
                *p = 0;
                if (!u)
                    *--p = '0';
                else {
                    while (u) {
                        unsigned long digit = u & 15;
                        if (digit < 10)
                            *--p = digit + '0';
                        else
                            *--p = digit + 'a' - 10;
                        u >>= 4;
                    }
                }
                if (pad && pad < p)
                    p = pad;
                while (*p)
                    _putchar(*p++);
                break;
            case 'd':
                if (length == 'l')
                    n = *(long *)(++args - 1);
                else if (length == 'h')
                    n = *(short *)(++args - 1);
                else
                    n = *(int *)(++args - 1);
                p = buf + 31;
                *p = 0;
                if (!n)
                    *--p = '0';
                else {
                    if (n < 0) {
                        n = -n;
                        _putchar('-');
                    }
                    while (n) {
                        *--p = n % 10 + '0';
                        n /= 10;
                    }
                }
                if (pad && pad < p)
                    p = pad;
                while (*p)
                    _putchar(*p++);
                break;
            case 'u':
                if (length == 'l')
                    u = *(unsigned long *)(++args - 1);
                else if (length == 'h')
                    u = *(unsigned short *)(++args - 1);
                else
                    u = *(unsigned int *)(++args - 1);
                p = buf + 31;
                *p = 0;
                if (!u)
                    *--p = '0';
                else {
                    while (u) {
                        *--p = u % 10 + '0';
                        u /= 10;
                    }
                }
                if (pad && pad < p)
                    p = pad;
                while (*p)
                    _putchar(*p++);
                break;
            case 'e':
            case 'f': {
                float f = *(float *)(++args - 1);
                if (f == 0.0f)
                    _putchar('0');
                else
                    printfloat(f);
                break;
            }
            case 's': {
                char *str = *(char **)(++args - 1);
                if (!*str) {
                    _putchar('(');
                    _putchar('n');
                    _putchar('u');
                    _putchar('l');
                    _putchar('l');
                    _putchar(')');
                } else {
                    p = str;
                    do {
                        _putchar(*p++);
                    } while (*p);
                }
                break;
            }
            case 'c':
                n = *(char *)(++args - 1);
                _putchar(n);
                break;
            }
        } else
            _putchar(*fmt);
    }
}

void kprintf(const char *fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    _printf(fmt, (long *)(void *)args);
    va_end(args);
}

void scePrintf(const char *fmt, ...)
{
    va_list args;
    void (*saved)(int) = _putchar;
    _putchar = deci2Putchar;
    va_start(args, fmt);
    _printf(fmt, (long *)(void *)args);
    va_end(args);
    _putchar = saved;
}
