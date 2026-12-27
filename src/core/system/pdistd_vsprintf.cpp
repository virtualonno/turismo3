#include "core/system/pdistd_print_format.h"
#include "core/rtti/type_info_storage.h"
#include "gt3/edition_manifest.h"
#include "core/system/rtti_runtime.h"

// PrintTarget sat in the unnamed namespace of vsprintf.cxx, whose generated name
// ends in characters drawn at random on each compile. Its type information is
// spelled out under the class's linkage name so the vtable resolves to it.
namespace pdistd { namespace vsprintf_detail { class PrintTarget; } }
typedef TypeInfoStorage<pdistd::vsprintf_detail::PrintTarget> PrintTargetTypeInfo;

extern "C" {
static const char printTargetTypeName[] = GT3_VSPRINTF_TARGET_TYPE_NAME;
extern int __tiQ26pdistd21PrintFormatTargetBase[2];

inline void *__tfQ36pdistd15vsprintf_detail11PrintTarget() {
    if (!PrintTargetTypeInfo::words[0]) {
        __tfQ26pdistd21PrintFormatTargetBase();
        __rtti_si(PrintTargetTypeInfo::words, printTargetTypeName, __tiQ26pdistd21PrintFormatTargetBase);
    }
    return PrintTargetTypeInfo::words;
}
}

namespace pdistd {

namespace vsprintf_detail {

class PrintTarget : public PrintFormatTargetBase {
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

} // namespace vsprintf_detail

int vsprintf(char *buf, const char *fmt, va_list ap) {
    vsprintf_detail::PrintTarget target(buf);
    int written = target.vformat(fmt, ap);
    target.putChar('\0');
    return written;
}

} // namespace pdistd
