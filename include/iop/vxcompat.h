#ifndef IOP_VXCOMPAT_H
#define IOP_VXCOMPAT_H

#include "iop/types.h"

typedef struct vx_sem *SEM_ID;
typedef struct vx_msgq *MSG_Q_ID;
typedef struct vx_wdog *WDOG_ID;

#define WAIT_FOREVER    (-1)
#define NO_WAIT         0

#define SEM_EMPTY       0
#define SEM_FULL        1

extern void *vx_alloc_sys(size_t size);
extern void errnoSet(int err);
extern int errnoGet(void);
extern void vx_err_print(int line, const char *name, u_int arg);

extern int semDelete(SEM_ID sem);
extern void semGiveTimeout(SEM_ID sem);
extern SEM_ID semBCreate(int options, int initialState);
extern SEM_ID semCCreate(int options, int initialCount);
extern int semTake(SEM_ID sem, int timeout);
extern int semFlush(SEM_ID sem);
extern int semGive(SEM_ID sem);

extern MSG_Q_ID msgQCreate(int maxMsgs, int maxMsgLength, int options);
extern int msgQDelete(MSG_Q_ID msgQId);
extern int msgQSend(MSG_Q_ID msgQId, void *buffer, int nBytes, int timeout, int priority);
extern int msgQReceive(MSG_Q_ID msgQId, void *buffer, int maxNBytes, int timeout);

extern int taskSpawn(const char *name, int priority, int options, int stackSize,
                     void (*entryPt)(void *), void *arg1, int arg2, int arg3,
                     int arg4, int arg5, int arg6, int arg7, int arg8, int arg9, int arg10);
extern int taskDelete(int tid);
extern int taskPrioritySet(int tid, int newPriority);

extern WDOG_ID wdCreate(void);
extern int wdDelete(WDOG_ID wdId);
extern int wdStart(WDOG_ID wdId, int delay, void (*pRoutine)(void *), void *parameter);
extern int wdCancel(WDOG_ID wdId);

extern int sysClkRateGet(void);
extern int taskDelay(int ticks);
extern u_int tickGet(void);
extern void bcopyLongs(const void *source, void *destination, int nlongs);

extern int taskLock(void);
extern int taskUnlock(void);
extern int intLock(void);
extern void intUnlock(int oldSR);
extern int intContext(void);

extern int intrConnect(int irq, void (*handler)(void *), void *param, u_int gp);
extern void intrEnable(int level);
extern void intrDisable(int level);
extern void vx_noop_0(void);
extern int vx_zero_0(void);
extern int vx_zero_1(void);
extern void vx_noop_1(void);

extern int hexdump(u_int addr, void *ptr, int nbytes);
extern void assert_fail(const char *expr, const char *file, int line);

extern void *ilink_malloc(size_t size);
extern void ilink_free(void *ptr);
extern void *sys_malloc(size_t size);
extern int sys_free(void *ptr);
extern int link_dprintf(const char *fmt, ...);

#endif /* IOP_VXCOMPAT_H */
