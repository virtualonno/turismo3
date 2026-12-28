#include "core/system/pdistd_print_format.h"

extern void printString(const char *text);

namespace {

class PrintTarget : public pdistd::PrintFormatTargetBase {
    char *m_buffer;
    int m_limit;
    int m_pos;

public:
    PrintTarget(char *buffer, int capacity);
    virtual ~PrintTarget();
    virtual int putChar(int c);
    void flush();
};

PrintTarget::PrintTarget(char *buffer, int capacity)
    : m_buffer(buffer), m_limit(capacity - 1), m_pos(0) {}

PrintTarget::~PrintTarget() {}

int PrintTarget::putChar(int c) {
    if (m_pos == m_limit) {
        flush();
    }
    m_buffer[m_pos++] = (char)c;
    return 0;
}

void PrintTarget::flush() {
    if (m_pos != 0) {
        m_buffer[m_pos] = '\0';
        printString(m_buffer);
        m_pos = 0;
    }
}

} // anonymous namespace

namespace pdistd {

int vprintf(const char *fmt, va_list ap) {
    char buffer[256];
    PrintTarget target(buffer, 256);
    int written = target.vformat(fmt, ap);
    target.flush();
    return written;
}

int printf(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    int written = vprintf(fmt, ap);
    va_end(ap);
    return written;
}

} // namespace pdistd
