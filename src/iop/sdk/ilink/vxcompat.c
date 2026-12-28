#include "iop/intrman.h"
#include "iop/stdio.h"
#include "iop/sysclib.h"
#include "iop/sysmem.h"
#include "iop/thbase.h"
#include "iop/thevent.h"
#include "iop/vxcompat.h"

#define KE_CPUDI                (-102)
#define KE_FOUND_HANDLER        (-104)
#define KE_EVF_COND             (-421)

struct vx_sem {
    int lock_ef;
    int ef;
    int count;
    void *magic;
};

struct vx_msg_slot {
    void *data;
    int len;
};

struct vx_msgq {
    struct vx_msg_slot *slots;
    int head;
    int tail;
    SEM_ID can_get;
    SEM_ID can_put;
    int max_len;
    int max_msgs;
    int unused_ef;
    void *magic;
};

struct vx_wdog {
    void *magic;
    void (*routine)(void *);
    void *param;
};

struct vx_intr_arg {
    u_int gp;
    void (*handler)(void *);
    void *param;
};

static int sysClkRate = 60;

static struct vx_intr_arg intr_arg;
static int task_lock_oldstat;
static int task_lock_count;

int vx_errno __asm__("cmn_90_vx_errno");

static int semCTake(SEM_ID sem, int timeout);
static int semCGive(SEM_ID sem);
static u_int wd_alarm_cb(void *common);
static int intr_trampoline(void *arg);

void *vx_alloc_sys(size_t size) {
    return AllocSysMemory(ALLOC_FIRST, size, NULL);
}

void errnoSet(int err) {
    vx_errno = err;
}

int errnoGet(void) {
    return 0;
}

void vx_err_print(int line, const char *name, u_int arg) {
    printf("%d: %s: 0x%x\n", line, name, arg);
}

int semDelete(SEM_ID sem) {
    if (sem == NULL || sem->magic != (void *)semDelete) {
        errnoSet(-2);
        return -1;
    }
    DeleteEventFlag(sem->ef);
    if (sem->lock_ef > 0) {
        DeleteEventFlag(sem->lock_ef);
    }
    sem->magic = NULL;
    ilink_free(sem);
    return 0;
}

void semGiveTimeout(SEM_ID sem) {
    if (sem != NULL && sem->magic == (void *)semDelete) {
        iSetEventFlag(sem->ef, 2);
    }
}

SEM_ID semBCreate(int options, int initialState) {
    struct EventFlagParam param;
    SEM_ID sem;
    int ef;

    sem = (SEM_ID)ilink_malloc(sizeof(struct vx_sem));
    if (sem == NULL) {
        errnoSet(-1);
        goto fail;
    }

    param.attr = EA_MULTI;
    if (initialState == SEM_FULL) {
        param.initPattern = 0xffffffff;
    } else {
        param.initPattern = 0;
    }
    param.option = 0;

    ef = CreateEventFlag(&param);
    sem->ef = ef;
    if (ef > 0) {
        sem->lock_ef = 0;
        sem->magic = (void *)semDelete;
        return sem;
    }
    printf("CreateEventFlag(): failed: %d\n", ef);

fail:
    if (sem != NULL) {
        if (sem->ef != 0) {
            DeleteEventFlag(sem->ef);
        }
        ilink_free(sem);
    }
    return NULL;
}

SEM_ID semCCreate(int options, int initialCount) {
    struct EventFlagParam param;
    SEM_ID sem;
    int ef;

    sem = (SEM_ID)ilink_malloc(sizeof(struct vx_sem));
    if (sem == NULL) {
        errnoSet(-1);
        goto fail;
    }

    param.attr = EA_MULTI;
    param.initPattern = 0;
    param.option = 0;
    ef = CreateEventFlag(&param);
    sem->ef = ef;
    if (ef <= 0) {
        printf("CreateEventFlag(): failed: %d\n", ef);
        goto fail;
    }

    param.initPattern = 0xffffffff;
    ef = CreateEventFlag(&param);
    sem->lock_ef = ef;
    if (ef > 0) {
        sem->count = initialCount;
        sem->magic = (void *)semDelete;
        return sem;
    }
    printf("CreateEventFlag(): failed: %d\n", ef);

fail:
    if (sem != NULL) {
        if (sem->lock_ef != 0) {
            DeleteEventFlag(sem->lock_ef);
        }
        if (sem->ef != 0) {
            DeleteEventFlag(sem->ef);
        }
        ilink_free(sem);
    }
    return NULL;
}

int semTake(SEM_ID sem, int timeout) {
    struct EventFlagInfo info;
    int oldstat;
    u_long respat;

    int err;

    if (sem == NULL || sem->magic != (void *)semDelete) {
        err = -2;
        goto err_out;
    }

    if (sem->lock_ef > 0) {
        return semCTake(sem, timeout);
    }

    if (timeout == NO_WAIT) {
        if (QueryIntrContext()) {
            if (iReferEventFlagStatus(sem->lock_ef, &info) != 0) {
                return -1;
            }
            if (info.currBits == 0) {
                errnoSet(-3);
                return -3;
            }
            iClearEventFlag(sem->ef, 0);
            return 0;
        }
        CpuSuspendIntr(&oldstat);
        if (PollEventFlag(sem->ef, 0xffffffff, WEF_OR | WEF_CLEAR, &respat) == KE_EVF_COND) {
            errnoSet(-3);
            CpuResumeIntr(oldstat);
            return -3;
        }
        ClearEventFlag(sem->ef, 0);
        CpuResumeIntr(oldstat);
        return 0;
    } else {
        if (QueryIntrContext()) {
            err = -4;
        err_out:
            errnoSet(err);
            return -1;
        }
        if (timeout == WAIT_FOREVER) {
            if (CpuSuspendIntr(&oldstat) == KE_CPUDI) {
                CpuEnableIntr();
            } else {
                CpuResumeIntr(oldstat);
            }
            WaitEventFlag(sem->ef, 1, WEF_OR | WEF_CLEAR, &respat);
            CpuResumeIntr(oldstat);
            return 0;
        }
        printf("timeout not supported\n");
        return -1;
    }
}

static int semCTake(SEM_ID sem, int timeout) {
    struct EventFlagInfo info;
    int oldstat;
    u_long respat;
    int r;

    if (QueryIntrContext()) {
        if (iReferEventFlagStatus(sem->lock_ef, &info) != 0) {
            return -1;
        }
        if (info.currBits != 0) {
            int cnt;
            iSetEventFlag(sem->lock_ef, 0);
            cnt = sem->count;
            sem->count = cnt - 1;
            if (cnt - 1 >= 0) {
                iSetEventFlag(sem->lock_ef, 0xffffffff);
                return 0;
            }
            sem->count = cnt;
            iSetEventFlag(sem->lock_ef, 0xffffffff);
        }
        errnoSet(-4);
        return -1;
    }

    if (CpuSuspendIntr(&oldstat) == KE_CPUDI) {
        CpuEnableIntr();
    } else {
        CpuResumeIntr(oldstat);
    }

    r = WaitEventFlag(sem->lock_ef, 0xffffffff, WEF_OR | WEF_CLEAR, &respat);
    if (r != 0) {
        printf(" semCTake(%08x): lock failed (%d)\n", (u_int)sem, r);
        CpuResumeIntr(oldstat);
        return -1;
    }

    {
        int cnt = sem->count;
        sem->count = cnt - 1;
        if (cnt - 1 >= 0) {
            SetEventFlag(sem->lock_ef, 0xffffffff);
            CpuResumeIntr(oldstat);
            return 0;
        }
        if (timeout == NO_WAIT) {
            sem->count = cnt;
            SetEventFlag(sem->lock_ef, 0xffffffff);
            errnoSet(-4);
            CpuResumeIntr(oldstat);
            return -1;
        }
    }

    if (timeout != WAIT_FOREVER) {
        SetEventFlag(sem->lock_ef, 0xffffffff);
        WaitEventFlag(sem->ef, 3, WEF_OR | WEF_CLEAR, &respat);
        if (respat & 2) {
            errnoSet(-3);
            CpuResumeIntr(oldstat);
            return -3;
        }
    } else {
        SetEventFlag(sem->lock_ef, 0xffffffff);
        WaitEventFlag(sem->ef, 1, WEF_OR | WEF_CLEAR, &respat);
    }

    CpuResumeIntr(oldstat);
    return 0;
}

int semFlush(SEM_ID sem) {
    struct EventFlagInfo info;
    u_long respat;

    if (sem == NULL || sem->magic != (void *)semDelete) {
        errnoSet(-2);
        return -1;
    }

    if (sem->lock_ef > 0) {
        return semCGive(sem);
    }

    if (QueryIntrContext()) {
        while (iReferEventFlagStatus(sem->lock_ef, &info) == 0) {
            if (info.numWaitThreads > 0) {
                iSetEventFlag(sem->ef, 1);
            }
        }
        return -1;
    }

    while (PollEventFlag(sem->ef, 1, WEF_OR | WEF_CLEAR, &respat) != 0) {
        SetEventFlag(sem->ef, 1);
    }
    return 0;
}

int semGive(SEM_ID sem) {
    if (sem == NULL || sem->magic != (void *)semDelete) {
        errnoSet(-2);
        return -1;
    }

    if (sem->lock_ef > 0) {
        return semCGive(sem);
    }

    if (QueryIntrContext()) {
        iSetEventFlag(sem->ef, 1);
    } else {
        SetEventFlag(sem->ef, 1);
    }
    return 0;
}

static int semCGive(SEM_ID sem) {
    struct EventFlagInfo info;
    int oldstat;
    u_long respat;
    int cnt;

    if (QueryIntrContext()) {
        if (iReferEventFlagStatus(sem->lock_ef, &info) != 0) {
            return -1;
        }
        if (info.currBits == 0) {
            errnoSet(-4);
            return -1;
        }
        iSetEventFlag(sem->lock_ef, 0);
        cnt = sem->count;
        sem->count = cnt + 1;
        iSetEventFlag(sem->lock_ef, 0xffffffff);
        if (cnt < 0) {
            iSetEventFlag(sem->ef, 1);
        }
        return 0;
    }

    if (CpuSuspendIntr(&oldstat) == KE_CPUDI) {
        CpuEnableIntr();
    } else {
        CpuResumeIntr(oldstat);
    }

    if (WaitEventFlag(sem->lock_ef, 0xffffffff, WEF_OR | WEF_CLEAR, &respat) != 0) {
        CpuResumeIntr(oldstat);
        return -1;
    }

    cnt = sem->count;
    sem->count = cnt + 1;
    SetEventFlag(sem->lock_ef, 0xffffffff);
    if (cnt < 0) {
        SetEventFlag(sem->ef, 1);
    }
    CpuResumeIntr(oldstat);
    return 0;
}

MSG_Q_ID msgQCreate(int maxMsgs, int maxMsgLength, int options) {
    struct EventFlagParam unused_param;
    int err = 0;
    MSG_Q_ID q;
    int i;
    char *pool;
    (void)&unused_param;

    q = (MSG_Q_ID)ilink_malloc(sizeof(struct vx_msgq));
    if (q == NULL) {
        err = -1;
        goto fail;
    }

    q->max_msgs = maxMsgs;
    q->max_len = maxMsgLength;
    q->slots = (struct vx_msg_slot *)ilink_malloc(maxMsgs * sizeof(struct vx_msg_slot));
    if (q->slots == NULL) {
        err = -1;
        goto fail;
    }

    if ((u_int)maxMsgLength > 4) {
        int total = maxMsgs * maxMsgLength;
        pool = (char *)ilink_malloc(total);
        if (pool == NULL) {
            err = -1;
            goto fail;
        }
        bzero(pool, total);
        for (i = 0; i < maxMsgs; i++) {
            q->slots[i].len = 0;
            q->slots[i].data = pool;
            pool += maxMsgLength;
        }
    } else {
        for (i = 0; i < maxMsgs; i++) {
            q->slots[i].len = 0;
            q->slots[i].data = NULL;
        }
    }

    q->head = 0;
    q->tail = 0;
    q->can_get = semCCreate(options, 0);
    if (q->can_get == NULL) {
        printf("semCCreate(): failed\n");
        err = errnoGet();
        goto fail;
    }

    maxMsgs--;
    if (maxMsgs <= 0) {
        maxMsgs = 1;
    }
    q->can_put = semCCreate(options, maxMsgs);
    if (q->can_put == NULL) {
        printf("semCCreate(): failed\n");
        err = errnoGet();
        goto fail;
    }

    q->unused_ef = 0;
    q->magic = (void *)msgQCreate;
    return q;

fail:
    if (q != NULL) {
        if (q->unused_ef != 0) {
            DeleteEventFlag(q->unused_ef);
        }
        if (q->can_put != NULL) {
            semDelete(q->can_put);
        }
        if (q->can_get != NULL) {
            semDelete(q->can_get);
        }
        if (q->slots != NULL) {
            if ((u_int)q->max_len > 4) {
                if (q->slots[0].data != NULL) {
                    ilink_free(q->slots[0].data);
                }
            }
            ilink_free(q->slots);
        }
        ilink_free(q);
    }
    errnoSet(err);
    return NULL;
}

int msgQDelete(MSG_Q_ID msgQId) {
    if (msgQId == NULL || msgQId->magic != (void *)msgQCreate) {
        errnoSet(-2);
        return -1;
    }

    semDelete(msgQId->can_put);
    semDelete(msgQId->can_get);
    DeleteEventFlag(msgQId->unused_ef);

    if (msgQId->slots != NULL) {
        if ((u_int)msgQId->max_len > 4) {
            if (msgQId->slots[0].data != NULL) {
                ilink_free(msgQId->slots[0].data);
            }
        }
        ilink_free(msgQId->slots);
    }

    msgQId->magic = NULL;
    ilink_free(msgQId);
    return 0;
}

int msgQ_intLock(void) {
    int oldstat;
    if (!QueryIntrContext()) {
        CpuSuspendIntr(&oldstat);
    }
    return oldstat;
}

int msgQSend(MSG_Q_ID msgQId, void *buffer, int nBytes, int timeout, int priority) {
    int r;

    if (msgQId == NULL || msgQId->magic != (void *)msgQCreate) {
        errnoSet(-2);
        return -1;
    }

    if (nBytes > msgQId->max_len) {
        errnoSet(-5);
        return -1;
    }

    retry:
    r = semTake(msgQId->can_put, timeout);
    if (r < 0) {
        if (r == -3) {
            printf("semTake(msgQId->can_put): timeout\n");
            goto retry;
        }
        vx_err_print(597, "msgQSend(Take)", (u_int)msgQId->can_put);
        return -1;
    }

    if ((u_int)msgQId->max_len > 4) {
        bcopy(buffer, msgQId->slots[msgQId->tail].data, nBytes);
    } else {
        bcopy(buffer, &msgQId->slots[msgQId->tail].data, nBytes);
    }
    msgQId->slots[msgQId->tail].len = nBytes;

    msgQId->tail++;
    if (msgQId->tail >= msgQId->max_msgs) {
        msgQId->tail = 0;
    }

    if (semGive(msgQId->can_get) < 0) {
        vx_err_print(614, "msgQSend(Give)", (u_int)msgQId->can_get);
        return -1;
    }
    return 0;
}

int msgQReceive(MSG_Q_ID msgQId, void *buffer, int maxNBytes, int timeout) {
    int r;
    int head;

    if (msgQId == NULL || msgQId->magic != (void *)msgQCreate) {
        errnoSet(-2);
        return -1;
    }

    retry:
    r = semTake(msgQId->can_get, timeout);
    if (r < 0) {
        if (r == -3) {
            printf("semTake(msgQId->can_get): timeout\n");
            goto retry;
        }
        vx_err_print(642, "msgQReceive(Take)", (u_int)msgQId->can_get);
        return -1;
    }

    head = msgQId->head;
    if (msgQId->slots[head].len < maxNBytes) {
        maxNBytes = msgQId->slots[head].len;
    }

    if ((u_int)msgQId->max_len > 4) {
        bcopy(msgQId->slots[head].data, buffer, maxNBytes);
    } else {
        bcopy(&msgQId->slots[head].data, buffer, maxNBytes);
    }

    msgQId->head++;
    if (msgQId->head >= msgQId->max_msgs) {
        msgQId->head = 0;
    }

    if (semGive(msgQId->can_put) < 0) {
        vx_err_print(658, "msgQReceive(Give)", (u_int)msgQId->can_put);
        return -1;
    }
    return maxNBytes;
}

int taskSpawn(const char *name, int priority, int options, int stackSize,
              void (*entryPt)(void *), void *arg1, int arg2, int arg3,
              int arg4, int arg5, int arg6, int arg7, int arg8, int arg9, int arg10) {
    struct ThreadParam param;
    int tid;

    if (priority > 126) {
        priority = 126;
    }

    param.initPriority = priority;
    param.stackSize = stackSize;
    param.option = 0;
    param.entry = entryPt;
    param.attr = TH_C;

    tid = CreateThread(&param);
    if (tid <= 0) {
        printf("CreateThread(): failed (%d)\n", tid);
        return -1;
    }

    if (StartThread(tid, arg1) != 0) {
        printf("StartThread(): failed\n");
        DeleteThread(tid);
        return -1;
    }
    return tid;
}

int taskDelete(int tid) {
    int err;

    err = TerminateThread(tid);
    if (err == 0) {
        err = DeleteThread(tid);
        if (err == 0) {
            return 0;
        }
    }
    printf("taskDelete(): err=%d\n", err);
    return -1;
}

int taskPrioritySet(int tid, int newPriority) {
    return ChangeThreadPriority(tid, newPriority);
}

WDOG_ID wdCreate(void) {
    WDOG_ID wd;

    wd = (WDOG_ID)AllocSysMemory(ALLOC_FIRST, sizeof(struct vx_wdog), NULL);
    if (wd == NULL) {
        return NULL;
    }
    wd->magic = (void *)wdCreate;
    wd->routine = NULL;
    wd->param = NULL;
    return wd;
}

int wdDelete(WDOG_ID wdId) {
    if (wdId->magic != (void *)wdCreate) {
        return -1;
    }
    wdCancel(wdId);
    FreeSysMemory(wdId);
    return 0;
}

static u_int wd_alarm_cb(void *common) {
    WDOG_ID wd = (WDOG_ID)common;
    wd->routine(wd->param);
    return 0;
}

int wdStart(WDOG_ID wdId, int delay, void (*pRoutine)(void *), void *parameter) {
    struct SysClock clock;
    long long ticks = (33868800 / sysClkRate) * delay;

    if (wdId->magic != (void *)wdCreate) {
        return -1;
    }

    clock.hi = (u_int)((u_long64)ticks >> 32);
    clock.low = (u_int)ticks;
    wdId->routine = pRoutine;
    wdId->param = parameter;

    if (QueryIntrContext()) {
        if (iSetAlarm(&clock, wd_alarm_cb, wdId) != 0) {
            return -1;
        }
    } else {
        if (SetAlarm(&clock, wd_alarm_cb, wdId) != 0) {
            return -1;
        }
    }
    return 0;
}

int wdCancel(WDOG_ID wdId) {
    if (wdId->magic != (void *)wdCreate) {
        return -1;
    }

    if (QueryIntrContext()) {
        if (iCancelAlarm(wd_alarm_cb, wdId) != 0) {
            return -1;
        }
    } else {
        if (CancelAlarm(wd_alarm_cb, wdId) != 0) {
            return -1;
        }
    }
    return 0;
}

int sysClkRateGet(void) {
    return sysClkRate;
}

int taskDelay(int ticks) {
    struct SysClock clock;
    u_long sec;
    u_long usec;
    long long clk = (33868800 / sysClkRate) * ticks;

    clock.hi = (u_int)((u_long64)clk >> 32);
    clock.low = (u_int)clk;
    SysClock2USec(&clock, &sec, &usec);
    usec += sec * 1000000;
    return DelayThread(usec);
}

u_int tickGet(void) {
    struct SysClock clock;
    u_long sec;
    u_long usec;

    GetSystemTime(&clock);
    SysClock2USec(&clock, &sec, &usec);
    return sec * 60 + (int)usec / 16666;
}

void bcopyLongs(const void *source, void *destination, int nlongs) {
    bcopy(source, destination, nlongs * 4);
}

int taskLock(void) {
    int oldstat;

    if (task_lock_count == 0) {
        if (CpuSuspendIntr(&oldstat) != 0) {
            return -1;
        }
        task_lock_oldstat = oldstat;
        task_lock_count++;
        return 0;
    }
    return -1;
}

int taskUnlock(void) {
    if (--task_lock_count == 0) {
        CpuResumeIntr(task_lock_oldstat);
    }
    return 0;
}

int intLock(void) {
    int oldstat;
    CpuSuspendIntr(&oldstat);
    return oldstat;
}

void intUnlock(int oldSR) {
    CpuResumeIntr(oldSR);
}

int intContext(void) {
    return QueryIntrContext() != 0;
}

static int intr_trampoline(void *arg) {
    struct vx_intr_arg *ia = (struct vx_intr_arg *)arg;
    __asm__ volatile("addu $28, %0, $0" : : "r"(ia->gp));
    ia->handler(ia->param);
    return 1;
}

int intrConnect(int irq, void (*handler)(void *), void *param, u_int gp) {
    int r;

    link_dprintf("intrConnect(gp=0x%08x)\n", gp);
    intr_arg.gp = gp;
    intr_arg.handler = handler;
    intr_arg.param = param;

    r = RegisterIntrHandler(IOP_IRQ_ILINK, 1, intr_trampoline, &intr_arg);
    if (r == KE_FOUND_HANDLER) {
        ReleaseIntrHandler(IOP_IRQ_ILINK);
        r = RegisterIntrHandler(IOP_IRQ_ILINK, 1, intr_trampoline, &intr_arg);
    }
    if (r != 0) {
        printf("RegisterIntrHandler(%d): failed\n", IOP_IRQ_ILINK);
        return -1;
    }
    return 0;
}

void intrEnable(int level) {
    if (level == 0) {
        EnableIntr(IOP_IRQ_ILINK);
    }
}

void intrDisable(int level) {
    int res;
    if (level == 0) {
        DisableIntr(IOP_IRQ_ILINK, &res);
    }
}

void vx_noop_0(void) {
}

int vx_zero_0(void) {
    return 0;
}

int vx_zero_1(void) {
    return 0;
}

void vx_noop_1(void) {
}

int hexdump(u_int addr, void *ptr, int nbytes) {
    u_int buf[4];
    u_int *data = (u_int *)ptr;
    int nwords;
    int i;

    if (nbytes > 0) {
        nwords = (u_int)(nbytes + 3) >> 2;
        while (nwords >= 4) {
            printf("%08x:\t", addr);
            for (i = 0; i < 4; i++) {
                printf("%08x:", buf[i] = data[i]);
            }
            printf("|");
            for (i = 0; i < 4; i++) {
                u_int w = buf[i];
                u_int c0, c1, c2, c3;
                u_int ch;
                ch = w & 0xff;
                c0 = isprint(ch) ? ch : '.';
                ch = (w >> 8) & 0xff;
                c1 = isprint(ch) ? ch : '.';
                ch = (w >> 16) & 0xff;
                c2 = isprint(ch) ? ch : '.';
                ch = w >> 24;
                c3 = isprint(ch) ? ch : '.';
                printf("%c%c%c%c|", c0, c1, c2, c3);
            }
            addr += 16;
            data += 4;
            nwords -= 4;
            printf("\n");
        }

        if (nwords > 0) {
            printf("%08x:\t", addr);
            for (i = 0; i < nwords; i++) {
                printf("%08x:", buf[i] = data[i]);
            }
            for (; i < 4; i++) {
                printf("        :");
            }
            printf("|");
            for (i = 0; i < nwords; i++) {
                u_int w = buf[i];
                u_int c0, c1, c2, c3;
                u_int ch;
                ch = w & 0xff;
                c0 = isprint(ch) ? ch : '.';
                ch = (w >> 8) & 0xff;
                c1 = isprint(ch) ? ch : '.';
                ch = (w >> 16) & 0xff;
                c2 = isprint(ch) ? ch : '.';
                ch = w >> 24;
                c3 = isprint(ch) ? ch : '.';
                printf("%c%c%c%c|", c0, c1, c2, c3);
            }
            for (; i < 4; i++) {
                printf("    |");
            }
            printf("\n");
        }
        return 0;
    }
}

void assert_fail(const char *expr, const char *file, int line) {
    printf("ASSERTION FAILED: %s at %d in %s\n", expr, line, file);
}
