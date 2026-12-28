#ifndef MTAPMAN_H
#define MTAPMAN_H

#include "iop/types.h"

extern int mtapPortOpen(int port);
extern int mtapPortClose(int port);
extern int mtapGetConnection(int port);
extern int mtapGetSlotNumber(int port);
extern int mtapChangeSlot(int port, int slot);

extern int mtap_change_main_priority(int pri);
extern int mtap_get_module_version(void);

extern int mtap_set_sif_priority(int pri);
extern int mtap_change_sif_priority(int pri);
extern int mtap_init_sif_routines(void);

#endif /* MTAPMAN_H */
