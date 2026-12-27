#ifndef LOADER_THREAD_H
#define LOADER_THREAD_H

#include "ee_hw.h"

/* kInitPatch installs the handler image and its exception vector. */
extern unsigned char threadPatchImage[1856] __asm__("k_patch_area_80076000");
extern unsigned char threadPatchVector[32] __asm__("k_patch_area_00082000");

/* The interrupt form of GetThreadId (call -47) names the interrupted thread. */
static __inline__ int iGetThreadId(void)
{
    return ee_syscall_iget_thread_id();
}

#endif
