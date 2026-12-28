#ifndef GT3_CORE_LIB_KERNEL_H
#define GT3_CORE_LIB_KERNEL_H

#include <eetypes.h>

/* Symbols supplied by the EE startup objects and libkernl. */
extern void *_gp;
extern char __ps2_klibinfo__[16];
extern unsigned char kernelPatchImage[1856];
extern unsigned char kernelPatchVector[32];
void _Exit(int status);
void kprintf(const char *fmt, ...);

void _kSetSyscall(int num, void *func);
int _kCopy(void *dst, const void *src, u_int size);
int _kCopyBytes(u_int *dst, const u_int *src, u_int size);
void *_kGetSyscall(int num);

#endif
