#ifndef IOP_SECRMAN_H
#define IOP_SECRMAN_H

#include "iop/types.h"

/*
 * Sony PS2 IOP MagicGate Security Manager (`secrman` v1.03) library interface.
 *
 * Imported ordinals in MCMAN.IRX:
 *   ord 4: SecrSetMcCommandHandler
 *   ord 5: SecrSetMcDevIDHandler
 *   ord 6: SecrAuthCard
 */

typedef int (*McCommandHandler_t)(int port, int slot, void *buf);
typedef int (*McDevIDHandler_t)(int port, int slot);

/* ord 4 */ extern void SecrSetMcCommandHandler(McCommandHandler_t handler);
/* ord 5 */ extern void SecrSetMcDevIDHandler(McDevIDHandler_t handler);
/* ord 6 */ extern int SecrAuthCard(int port, int slot, int cnum);

#endif /* IOP_SECRMAN_H */
