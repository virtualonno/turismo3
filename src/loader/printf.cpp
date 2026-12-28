#include "loader/print.h"

namespace {

class PrintTarget : public pdistd::PrintFormatTargetBase {
    char *buffer;
    unsigned int limit;
    unsigned int length;
public:
    PrintTarget(char *buffer, unsigned int size);
    virtual ~PrintTarget();
    virtual int put(int c);
    void flush();
};

PrintTarget::PrintTarget(char *buffer, unsigned int size)
    : buffer(buffer), limit(size - 1), length(0) {}

PrintTarget::~PrintTarget() {}

int PrintTarget::put(int c) {
    if (length == limit)
        flush();
    buffer[length++] = c;
    return 0;
}

void PrintTarget::flush() {
    if (length) {
        buffer[length] = 0;
        pdistd::printString(buffer);
        length = 0;
    }
}

}

namespace pdistd {

int vprintf(const char *format, va_list args) {
    char buffer[256];
    PrintTarget target(buffer, sizeof(buffer));
    int result = target.format(format, args);
    target.flush();
    return result;
}

int printf(const char *format, ...) {
    va_list args;
    va_start(args, format);
    int result = vprintf(format, args);
    va_end(args);
    return result;
}

}
