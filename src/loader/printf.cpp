#include "gt3/edition_manifest.h"
#include "loader/print.h"
#include "core/system/rtti_runtime.h"

// The original class sat in the unnamed namespace of printf.cxx, whose generated
// name carries characters drawn at random on each compile. Its type information
// is declared under the class's linkage name so the vtable resolves to it.
extern "C" void *__tfQ26pdistd11PrintTarget();

namespace pdistd {

class PrintTarget : public PrintFormatTargetBase {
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
        printString(buffer);
        length = 0;
    }
}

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

// GNU v2 single-inheritance type information: the object is filled in on first use.
extern "C" {
static const char printTargetTypeName[] = GT3_PRINTF_TARGET_TYPE_NAME;
int printTargetType[3];
extern int __tiQ26pdistd21PrintFormatTargetBase[2];

inline void *__tfQ26pdistd11PrintTarget() {
    if (!printTargetType[0]) {
        __tfQ26pdistd21PrintFormatTargetBase();
        __rtti_si(printTargetType, printTargetTypeName, __tiQ26pdistd21PrintFormatTargetBase);
    }
    return printTargetType;
}
}
