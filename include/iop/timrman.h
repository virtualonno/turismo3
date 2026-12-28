#ifndef IOP_TIMRMAN_H
#define IOP_TIMRMAN_H

#include "iop/types.h"

extern int ReferHardTimer(int source, int size, int mode, int mask);
extern int FreeHardTimer(int timid);
extern u_long GetTimerCounter(int timid);

#endif /* IOP_TIMRMAN_H */
