#ifndef IOP_DMACMAN_H
#define IOP_DMACMAN_H

#include "iop/types.h"

#define IOP_DMAC_SIO2in     11
#define IOP_DMAC_SIO2out    12

#define DMAC_TO_MEM         0
#define DMAC_FROM_MEM       1

extern int sceDmacRequest(u_int ch, void *addr, u_int size, u_int count, int dir);
extern void sceDmacTransfer(u_int ch);
extern void sceSetDMAPriority(u_int ch, int priority);
extern void sceEnableDMAChannel(u_int ch);
extern void sceDisableDMAChannel(u_int ch);

#endif /* IOP_DMACMAN_H */
