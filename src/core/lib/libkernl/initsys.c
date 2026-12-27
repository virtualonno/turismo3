/* CORE and the loader link the same start-up module of libkernl. */
#include "ee_hw.h"
#include "gt3/edition.h"

#if GT3_SDK_224
int _set_syscall(int num, void *func)
{
    EE_SYSCALL(116);
}
#endif

#include "loader/lib/libkernl/initsys.c"
