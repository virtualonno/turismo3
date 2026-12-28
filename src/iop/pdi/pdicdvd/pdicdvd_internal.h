#ifndef PDI_PDICDVD_INTERNAL_H
#define PDI_PDICDVD_INTERNAL_H

#include "iop/cdvdman.h"
#include "iop/kernel.h"
#include "iop/libpdi.h"
#include "iop/pdicdvd.h"

extern void pdiCdvdClearDiscCheck(void);
extern void pdiCdvdSetDiscCheck(const u_int *stamp);
extern void pdiCdvdGetClock(u_int *out);
extern void pdiCdvdInit(void);
extern void pdiCdvdRpcThread(void *arg);
extern void pdiCdvdClockRpcThread(void *arg);

extern struct export_table _exp_pdicdvd;

#endif /* PDI_PDICDVD_INTERNAL_H */
