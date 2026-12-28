#ifndef IOP_THEVENT_H
#define IOP_THEVENT_H

#include "iop/types.h"

#define EA_SINGLE 0
#define EA_MULTI  2

#define WEF_AND   0x00
#define WEF_OR    0x01
#define WEF_CLEAR 0x10

#define EW_AND    0x00
#define EW_OR     0x01
#define EW_CLEAR  0x10

struct EventFlagParam {
    u_int attr;
    u_int option;
    u_int initPattern;
};

struct EventFlagInfo {
    u_int attr;
    u_int option;
    u_int initBits;
    u_int currBits;
    int numWaitThreads;
    int reserved1;
    int reserved2;
};

extern int CreateEventFlag(struct EventFlagParam *param);
extern int DeleteEventFlag(int ef);
extern int SetEventFlag(int ef, u_long bitpattern);
extern int iSetEventFlag(int ef, u_long bitpattern);
extern int ClearEventFlag(int ef, u_long bitpattern);
extern int iClearEventFlag(int ef, u_long bitpattern);
extern int WaitEventFlag(int ef, u_long bitpattern, int mode, u_long *resultpat);
extern int PollEventFlag(int ef, u_long bitpattern, int mode, u_long *resultpat);
extern int iReferEventFlagStatus(int ef, struct EventFlagInfo *info);

#endif /* IOP_THEVENT_H */
