/* Clean-room PlayStation 2 EE Kernel & libkernl ABI header. */
#ifndef _PS2SDK_EEKERNEL_H
#define _PS2SDK_EEKERNEL_H

#include <eetypes.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Interrupt enable / disable helpers (R5900 DI erratum guarded; DIntr/EIntr in 2.4.2+). */
#ifndef DI
#define DI() DIntr()
#endif

#ifndef EI
#define EI() EIntr()
#endif

/* EE pipeline and load synchronization barriers. */
#define EE_SYNC_P() __asm__ __volatile__("sync.p")
#define EE_SYNC_L() __asm__ __volatile__("sync.l")

/* INTC interrupt causes. */
#define INTC_GS        0
#define INTC_SBUS      1
#define INTC_VBLANK_S  2
#define INTC_VBLANK_E  3
#define INTC_VIF0      4
#define INTC_VIF1      5
#define INTC_VU0       6
#define INTC_VU1       7
#define INTC_IPU       8
#define INTC_TIM0      9
#define INTC_TIM1      10

struct ThreadParam {
    int status;
    void (*entry)(void *);
    void *stack;
    int stackSize;
    void *gpReg;
    int initPriority;
    int currentPriority;
    u_int attr;
    u_int option;
    int waitType;
    int waitId;
    int wakeupCount;
};

struct SemaParam {
    int currentCount;
    int maxCount;
    int initCount;
    int numWaitThreads;
    u_int attr;
    u_int option;
};

/* Kernel syscalls (klib.s) */
void ResetEE(u_int init_bitfield);
void SetGsCrt(short int interlace, short int mode, short int ffmode);
void Exit(int status);
void LoadExecPS2(const char *filename, int argc, char *argv[]);
int RemoveSbusIntcHandler(int cause);
void _ExecPS2(void *entry, void *gp, int argc, char *argv[]);
void ExecPS2(void *entry, void *gp, int argc, char *argv[]);

int AddIntcHandler(int cause, int (*handler)(int), int next);
int AddIntcHandler2(int cause, int (*handler)(int, void *, void *), int next, void *arg);
int RemoveIntcHandler(int cause, int handler_id);
int AddDmacHandler(int channel, int (*handler)(int), int next);
int AddDmacHandler2(int channel, int (*handler)(int, void *, void *), int next, void *arg);
int RemoveDmacHandler(int channel, int handler_id);

int _EnableIntc(int cause);
int _DisableIntc(int cause);
int _EnableDmac(int channel);
int _DisableDmac(int channel);
int _iEnableIntc(int cause);
int _iDisableIntc(int cause);
int _iEnableDmac(int channel);
int _iDisableDmac(int channel);

/* Wrapper functions (intr.c) */
int EnableIntc(int cause);
int DisableIntc(int cause);
int EnableDmac(int channel);
int DisableDmac(int channel);
int SetAlarm(u_short time, void (*handler)(int, u_short, void *), void *arg);
int ReleaseAlarm(int id);
int iEnableIntc(int cause);
int iDisableIntc(int cause);
int iEnableDmac(int channel);
int iDisableDmac(int channel);
int iSetAlarm(u_short time, void (*handler)(int, u_short, void *), void *arg);
int iReleaseAlarm(int id);

int CreateThread(struct ThreadParam *param);
int DeleteThread(int thread_id);
int StartThread(int thread_id, void *arg);
void ExitThread(void);
void ExitDeleteThread(void);
int TerminateThread(int thread_id);
int iTerminateThread(int thread_id);
int DisableDispatchThread(void);
int EnableDispatchThread(void);
int ChangeThreadPriority(int thread_id, int priority);
int iChangeThreadPriority(int thread_id, int priority);
int RotateThreadReadyQueue(int priority);
int _iRotateThreadReadyQueue(int priority);
int iRotateThreadReadyQueue(int priority);
int ReleaseWaitThread(int thread_id);
int iReleaseWaitThread(int thread_id);
int GetThreadId(void);
int ReferThreadStatus(int thread_id, struct ThreadParam *info);
int iReferThreadStatus(int thread_id, struct ThreadParam *info);
int SleepThread(void);
int WakeupThread(int thread_id);
int _iWakeupThread(int thread_id);
int _iSuspendThread(int thread_id);
int iWakeupThread(int thread_id);
int CancelWakeupThread(int thread_id);
int iCancelWakeupThread(int thread_id);
int SuspendThread(int thread_id);
int iSuspendThread(int thread_id);
int ResumeThread(int thread_id);
int iResumeThread(int thread_id);
int JoinThread(void);

void *EndOfHeap(void);

int CreateSema(struct SemaParam *param);
int DeleteSema(int sema_id);
int SignalSema(int sema_id);
int iSignalSema(int sema_id);
int WaitSema(int sema_id);
int PollSema(int sema_id);
int iPollSema(int sema_id);
int ReferSemaStatus(int sema_id, struct SemaParam *info);
int iReferSemaStatus(int sema_id, struct SemaParam *info);

void SetOsdConfigParam(void *addr);
void GetOsdConfigParam(void *addr);
int SetOsdConfigParam2(void *addr, int size, int offset);
int GetOsdConfigParam2(void *addr, int size, int offset);

void FlushCache(int mode);
void iFlushCache(int mode);
void SyncDCache(void *start, void *end);
void iSyncDCache(void *start, void *end);
void InvalidDCache(void *start, void *end);
void iInvalidDCache(void *start, void *end);

int GsGetIMR(void);
int iGsGetIMR(void);
int GsPutIMR(int imr);
int iGsPutIMR(int imr);
void SetVSyncFlag(int *flag, long *count);
int GetMemorySize(void);
int Deci2Call(int req, u_int *arg);

int DIntr(void);
int EIntr(void);
void VSync(void);
long VSync2(void);
void scePrintf(const char *fmt, ...);

#ifdef __cplusplus
}
#endif

#endif /* _PS2SDK_EEKERNEL_H */
