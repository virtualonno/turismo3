#include "core/system/pdistd_print_format.h"
#include "core/rtti/type_info_storage.h"
#include "gt3/edition_manifest.h"
#include "core/system/rtti_runtime.h"

extern void printString(const char *text);

// PrintTarget sat in the unnamed namespace of printf.cxx, whose generated name
// ends in characters drawn at random on each compile. Its type information is
// spelled out under the class's linkage name so the vtable resolves to it.
namespace pdistd { namespace printf_detail { class PrintTarget; } }
typedef TypeInfoStorage<pdistd::printf_detail::PrintTarget> PrintTargetTypeInfo;

extern "C" {
static const char printTargetTypeName[] = GT3_PRINTF_TARGET_TYPE_NAME;
extern int __tiQ26pdistd21PrintFormatTargetBase[2];

inline void *__tfQ36pdistd13printf_detail11PrintTarget() {
    if (!PrintTargetTypeInfo::words[0]) {
        __tfQ26pdistd21PrintFormatTargetBase();
        __rtti_si(PrintTargetTypeInfo::words, printTargetTypeName, __tiQ26pdistd21PrintFormatTargetBase);
    }
    return PrintTargetTypeInfo::words;
}
}

namespace pdistd {

namespace printf_detail {

class PrintTarget : public PrintFormatTargetBase {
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

} // namespace printf_detail

int vprintf(const char *fmt, va_list ap) {
    char buffer[256];
    printf_detail::PrintTarget target(buffer, 256);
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
