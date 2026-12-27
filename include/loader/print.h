#ifndef LOADER_PRINT_H
#define LOADER_PRINT_H

#include <stdarg.h>

namespace pdistd {

extern const unsigned long decimalPowers[635];

class PrintFormatTargetBase {
public:
    PrintFormatTargetBase();
    virtual ~PrintFormatTargetBase();
    virtual int put(int c);
    int format(const char *format, va_list args);
};

void printString(const char *text);
int vprintf(const char *format, va_list args);
int printf(const char *format, ...);

}

#ifdef __cplusplus
extern "C" {
#endif
int loaderBreakpoint1();
int loaderBreakpoint2();
#ifdef __cplusplus
}
#endif

#endif
