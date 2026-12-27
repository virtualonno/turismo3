/* Clean-room PlayStation 2 EE kernel syscall name/number definitions by SDK release. */
#ifndef _PS2SDK_KLIB_SYSCALLS_H
#define _PS2SDK_KLIB_SYSCALLS_H

#include "gt3/edition.h"

#if GT3_SDK_224
#define KLIB_INFO_STR          "PsIIlibkernl2240"
#define KLIB_SETALARM_NUM      "252"
#define KLIB_RELEASEALARM_NUM  "253"
#define KLIB_ISETALARM_NUM     "-254"
#define KLIB_IRELEASEALARM_NUM "-255"
#else
#define KLIB_INFO_STR          "PsIIlibkernl2220"
#define KLIB_SETALARM_NUM      "24"
#define KLIB_RELEASEALARM_NUM  "25"
#define KLIB_ISETALARM_NUM     "-30"
#define KLIB_IRELEASEALARM_NUM "-31"
#endif
#define KLIB_EXIT_SYM          "_Exit"
#define KLIB_LOADEXECPS2_SYM   "_LoadExecPS2"
#define KLIB_EXECPS2_SYM       "_ExecPS2"
#define KLIB_SETALARM_SYM      "SetAlarm"
#define KLIB_RELEASEALARM_SYM  "ReleaseAlarm"
#define KLIB_ISETALARM_SYM     "iSetAlarm"
#define KLIB_IRELEASEALARM_SYM "iReleaseAlarm"
#define KLIB_ISUSPENDTHREAD_SYM "_iSuspendThread"
#define KLIB_PRINT_SYM         "_print"
#define KLIB_EXECOSD_SYM       "_ExecOSD"
#define KLIB_EXTRA_SYSCALLS    ""

#endif /* _PS2SDK_KLIB_SYSCALLS_H */
