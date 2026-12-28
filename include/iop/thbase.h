#ifndef IOP_THBASE_H
#define IOP_THBASE_H

#include "iop/types.h"

#define TH_C                0x02000000
#define TH_SELF             0

#define THS_RUN             0x01
#define THS_READY           0x02
#define THS_WAIT            0x04
#define THS_SUSPEND         0x08
#define THS_DORMANT         0x10

#define KE_OK               0
#define KE_ILLEGAL_CONTEXT  (-100)
#define KE_ILLEGAL_PRIORITY (-403)

struct ThreadParam {
    u_int attr;
    u_int option;
    void (*entry)(void *);
    int stackSize;
    int initPriority;
};

struct ThreadInfo {
    u_int attr;
    u_int option;
    int status;
    void *entry;
    void *stack;
    int stackSize;
    void *gpReg;
    int initPriority;
    int currentPriority;
    int waitType;
    int waitId;
    int wakeupCount;
    u_long *regContext;
    u_int reserved[4];
};

struct SysClock {
    u_int low;
    u_int hi;
};

extern int CreateThread(struct ThreadParam *param);
extern int DeleteThread(int thid);
extern int StartThread(int thid, void *arg);
extern int ExitThread(void);
extern int TerminateThread(int thid);
extern int ChangeThreadPriority(int thid, int priority);
extern int iChangeThreadPriority(int thid, int priority);
extern int RotateThreadReadyQueue(int priority);
extern int iRotateThreadReadyQueue(int priority);
extern int GetThreadId(void);
extern int ReferThreadStatus(int thid, struct ThreadInfo *info);
extern int iReferThreadStatus(int thid, struct ThreadInfo *info);
extern int SleepThread(void);
extern int WakeupThread(int thid);
extern int iWakeupThread(int thid);
extern int DelayThread(u_int usec);
extern int GetSystemTime(struct SysClock *clock);
extern int SetAlarm(struct SysClock *clock, u_int (*handler)(void *), void *common);
extern int iSetAlarm(struct SysClock *clock, u_int (*handler)(void *), void *common);
extern int CancelAlarm(u_int (*handler)(void *), void *common);
extern int iCancelAlarm(u_int (*handler)(void *), void *common);
extern int USec2SysClock(u_int usec, struct SysClock *clock);
extern int SysClock2USec(struct SysClock *clock, u_long *sec, u_long *usec);

#endif /* IOP_THBASE_H */
