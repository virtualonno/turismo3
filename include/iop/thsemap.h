#ifndef IOP_THSEMAP_H
#define IOP_THSEMAP_H

#include "iop/types.h"

#define SA_THFIFO 0x000
#define SA_THPRI  0x001

struct SemaParam {
    u_int attr;
    u_int option;
    int initCount;
    int maxCount;
};

extern int CreateSema(struct SemaParam *param);
extern int DeleteSema(int semid);
extern int SignalSema(int semid);
extern int iSignalSema(int semid);
extern int WaitSema(int semid);
extern int PollSema(int semid);

#endif /* IOP_THSEMAP_H */
