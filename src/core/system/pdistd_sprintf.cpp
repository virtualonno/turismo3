#include "core/system/pdistd_print_format.h"

namespace pdistd {

int sprintf(char *buf, const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    int written = vsprintf(buf, fmt, ap);
    va_end(ap);
    return written;
}

} // namespace pdistd
