#ifndef GT3_CORE_SYSTEM_PDISTD_PRINT_FORMAT_H
#define GT3_CORE_SYSTEM_PDISTD_PRINT_FORMAT_H

#include <stdarg.h>

namespace pdistd {

class PrintFormatTargetBase {
public:
    PrintFormatTargetBase();
    virtual ~PrintFormatTargetBase();
    virtual int putChar(int c);

    int vformat(const char *fmt, va_list ap);
};

int vprintf(const char *fmt, va_list ap);
int printf(const char *fmt, ...);
int vsprintf(char *buf, const char *fmt, va_list ap);
int sprintf(char *buf, const char *fmt, ...);

} // namespace pdistd

#endif
