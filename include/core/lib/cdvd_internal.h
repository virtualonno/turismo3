#ifndef GT3_CORE_LIB_CDVD_INTERNAL_H
#define GT3_CORE_LIB_CDVD_INTERNAL_H

#include <sif.h>
#include <stdio.h>
#include <string.h>
#include <eekernel.h>
#include <sifcmd.h>
#include <sifrpc.h>
#include <libcdvd.h>

#include "ee_hw.h"
#include "gt3/edition.h"
#include "gt3/edition_manifest.h"
#include "core/system/cdvd_rpc.h"
#include "core/lib/kernel.h"
#include "core/lib/cdvd_packets.h"

/* The command path stores the current command through a volatile lvalue. */
#define CD_SHARED(x) (*(volatile int *)&(x))

/* SDK 2.2.2 keeps the RPC buffers and callback numbers in BSS. */
#if !GT3_SDK_224
#define CD_RPC_SECTION ".bss"
#else
#define CD_RPC_SECTION ".data"
#endif

int sceCdNcmdDiskReady(void);
int sceCdSyncS(int mode);
int _sceCdCheckNcmd(int cmd);
int _sceCdCheckScmd(int cmd);
int _sceCdInitCB(void);
void _sceCdSemaInit(void);
void _sceCdSemaExit(void);
void _sceCd_callback_end(void *arg);
void _sceCd_cd_read_intr(void *arg);

#if !GT3_SDK_224
static __inline__ int sendAsyncNcmd(int function, int rpc, void *data, int size);
static __inline__ void setReadPacket(u_int lbn, u_int sectors, void *buf, sceCdRMode *mode);
#endif

#endif
