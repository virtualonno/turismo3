/* Clean-room PlayStation 2 libkernl syscall initialization. */
#include <eekernel.h>
#include "loader/io.h"

extern void kInitPatch(void);
extern int kStartThreadPatch(void);

#if LOADER_SDK_VERSION >= 224
extern int _set_syscall(int num, void *func);

static void _disable_private_syscalls(void)
{
    int i;
    for (i = 128; i < 256; ++i)
        _set_syscall(i, 0);
}

#endif

/* Only the later kernel clears the private syscall table before patching it. */
void _InitSys(void)
{
#if LOADER_SDK_VERSION >= 224
    _disable_private_syscalls();
#endif
    kInitPatch();
    kStartThreadPatch();
}
