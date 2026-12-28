#include "core/system/pdistd_print_format.h"

namespace {

class PrintTarget : public pdistd::PrintFormatTargetBase {
    char *m_ptr;

public:
    explicit PrintTarget(char *buf);
    virtual ~PrintTarget();
    virtual int putChar(int c);
};

PrintTarget::PrintTarget(char *buf) : m_ptr(buf) {}

PrintTarget::~PrintTarget() {}

int PrintTarget::putChar(int c) {
    *m_ptr++ = (char)c;
    return 0;
}

} // anonymous namespace

namespace pdistd {

int vsprintf(char *buf, const char *fmt, va_list ap) {
    PrintTarget target(buf);
    int written = target.vformat(fmt, ap);
    target.putChar('\0');
    return written;
}

} // namespace pdistd
