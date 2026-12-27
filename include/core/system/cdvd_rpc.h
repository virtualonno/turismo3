#ifndef GT3_CORE_SYSTEM_CDVD_RPC_H
#define GT3_CORE_SYSTEM_CDVD_RPC_H

#include "gt3/edition.h"

#if GT3_SDK_224
#define CD_PRINTF scePrintf
#else
extern int printf__6pdistdPCce(const char *, ...);
#define CD_PRINTF printf__6pdistdPCce
#endif

/* Read IOP replies through the EE uncached alias. */
#define CD_UNCACHED(p) ((void *)((u_int)(p) | 0x20000000U))

/* Waits a number of scan lines; the shared streaming source calls it by macro. */
extern void _sceCdDelayThread(unsigned short ticks);
#define CD_DELAY _sceCdDelayThread

#endif
