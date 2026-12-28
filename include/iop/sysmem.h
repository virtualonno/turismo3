#ifndef IOP_SYSMEM_H
#define IOP_SYSMEM_H

#include "iop/types.h"

#define ALLOC_FIRST 0
#define ALLOC_LAST  1
#define ALLOC_LADDR 2
#define ALLOC_LATER 2

/*
 * Sony IOP sysmem v1.1 internal export (ordinal 3):
 * returns a pointer to sysmem's internal state whose first word is the
 * upper IOP memory limit (0x007fff00 on 8MB TOOL units).
 */
extern u_int *QuerySysMemInternal(void);
extern void *AllocSysMemory(int type, u_long size, void *addr);
extern int FreeSysMemory(void *area);
extern u_long QueryMemSize(void);
extern u_long QueryMaxFreeMemSize(void);
extern u_long QueryTotalFreeMemSize(void);
extern int Kprintf(const char *fmt, ...);

#endif /* IOP_SYSMEM_H */
