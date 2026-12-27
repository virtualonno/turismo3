#include "core/lib/cdvd_internal.h"

char cdvdLibraryTag[16] = GT3_CDVD_LIBRARY_TAG;
#if !GT3_SDK_224
int cdvd_debug = 0;
int cdvd_cur_scmd = 0;
int cdvd_cur_cmd = 0;
int cdvd_cb_thread = 0;
volatile int cdvd_sema_a = -1;
volatile int cdvd_sema_b = -1;
volatile int cdvd_cb_sema = -1;
volatile int cdvd_cb_state = 0;
volatile int cdvd_init_busy = 0;
int cdvd_power_bind = -1;
int cdvd_fbind = -1;
int cdvd_nbind = -1;
int cdvd_ibind = -1;
int cdvd_sbind = -1;
int cdvd_ready_bind = -1;
int cdvd_init_bind = -1;
#else
int cdvd_debug = 0;
int cdvd_cb_thread = 0;
int cdvd_cur_scmd = 0;
int cdvd_cur_cmd = 0;
volatile int cdvd_cb_sema = -1;
volatile int cdvd_init_busy = 0;
volatile int cdvd_sema_a = -1;
volatile int cdvd_sema_b = -1;
volatile int cdvd_cb_state = 0;
volatile int cdvd_sema_state = 0;
int cdvd_nbind = -1;
int cdvd_power_bind = -1;
int cdvd_fbind = -1;
int cdvd_ready_bind = -1;
int cdvd_sbind = -1;
int cdvd_init_bind = -1;
#endif
int cdvd_init_count = 0;

void (*sceCdCbfunc)(int) __attribute__((section(".bss"))) = 0;
void (*cdvd_user_cb)(void *) __attribute__((section(".bss"))) = 0;
void *cdvd_user_cb_arg __attribute__((section(".bss"))) = 0;
volatile int sceCdCbfunc_num __attribute__((section(CD_RPC_SECTION))) = 0;
volatile int cdvd_cb_last_num __attribute__((section(CD_RPC_SECTION))) = 0;
volatile int cdvd_cb_pending __attribute__((section(".bss"))) = 0;
int cdvd_cur_thread __attribute__((section(".bss"))) = 0;
struct ThreadParam cdvd_cur_status __attribute__((section(".bss"))) = {0};
struct ThreadParam cdvd_cb_tparam __attribute__((section(".bss"))) = {0};
#if !GT3_SDK_224
u_int cdvd_ncmd_rbuf[24] __attribute__((section(".bss"), aligned(64))) = {0};
#else
u_int cdvd_ncmd_rbuf[16] __attribute__((aligned(64))) = {0};
/* The 2.2.4 library has 4,368 zero bytes here that no linked routine names. */
static u_char cdvd_ncmd_buffers[4368] __attribute__((aligned(64))) = {0};
#endif
sceSifClientData cdvd_power_cd __attribute__((section(".bss"))) = {0};
int cdvd_power_cmd __attribute__((section(".bss"))) = 0;
#if !GT3_SDK_224
/* The power-off call receives nothing, so its buffer is never named in code. */
u_int cdvd_power_rbuf[16] __attribute__((section(".bss"), aligned(64))) = {0};
#endif
CdSearchPacket cdvd_search_pkt __attribute__((section(".bss"), aligned(64))) = {0};
u_int cdvd_search_rbuf[16] __attribute__((section(".bss"), aligned(64))) = {0};
sceSifClientData cdvd_ncmd_cd __attribute__((section(CD_RPC_SECTION))) = {0};
sceSifClientData cdvd_search_cd __attribute__((section(".bss"))) = {0};

void _sceCdAlarmCB(int id, u_short time, void *arg)
{
    iSignalSema((int)arg);
    ee_sync_barrier();
    ee_ei_barrier();
}

void _sceCdDelayThread(u_short ticks)
{
    struct SemaParam sp;
    int sem;

    sp.initCount = 0;
    sp.maxCount = 1;
    sp.option = 0;
    sem = CreateSema(&sp);
    SetAlarm(ticks, _sceCdAlarmCB, (void *)sem);
    WaitSema(sem);
    DeleteSema(sem);
}

void (*sceCdCallback(void (*func)(int)))(int)
{
    void (*old)(int);

    if (sceCdSync(1))
        return 0;
    DIntr();
    old = sceCdCbfunc;
    sceCdCbfunc = func;
    EIntr();
    return old;
}

void _sceCd_callback_end(void *arg)
{
    sceCdCbfunc_num = *(int *)arg;
    cdvd_cb_last_num = sceCdCbfunc_num;
    if (sceCdCbfunc_num == 11) {
        sceCdCbfunc_num = 0;
        cdvd_cb_state = 0;
        return;
    }
    iSignalSema(cdvd_sema_a);
    if (cdvd_cb_thread != 0 && sceCdCbfunc != 0) {
        iSignalSema(cdvd_cb_sema);
    } else {
        cdvd_cb_state = 0;
    }
    sceCdCbfunc_num = 0;
}

void _Cdvd_cbLoop(void *arg)
{
    for (;;) {
        WaitSema(cdvd_cb_sema);
        if (sceCdCbfunc_num == -1) {
            cdvd_cb_state = 0;
            sceCdCbfunc_num = 0;
            cdvd_cb_thread = 0;
            cdvd_cb_pending = 0;
            ExitDeleteThread();
        }
        if (cdvd_debug > 0) {
            CD_PRINTF("sceCdCbfunc= %d sceCdCbfunc_num= %d\n", sceCdCbfunc, cdvd_cb_last_num);
        }
        if (sceCdCbfunc && cdvd_cb_last_num)
            sceCdCbfunc(cdvd_cb_last_num);
        cdvd_cb_state = 0;
    }
}

int sceCdInitEeCB(int prio, void *stack, int stackSize)
{
    int ret = 1;

    if (cdvd_cb_thread == 0) {
        cdvd_cur_thread = GetThreadId();
        ReferThreadStatus(cdvd_cur_thread, &cdvd_cur_status);
        cdvd_cb_tparam.stackSize = stackSize;
        cdvd_cb_tparam.gpReg = &_gp;
        cdvd_cb_tparam.entry = _Cdvd_cbLoop;
        cdvd_cb_tparam.stack = stack;
        cdvd_cb_tparam.initPriority = prio;
        cdvd_cb_thread = CreateThread(&cdvd_cb_tparam);
        StartThread(cdvd_cb_thread, 0);
    } else {
        ChangeThreadPriority(cdvd_cb_thread, prio);
        ret = 0;
    }
    return ret;
}

void _sceCd_cd_read_intr(void *arg)
{
    CdReadIntrData *p = (CdReadIntrData *)CD_UNCACHED(arg);
    u_char *dst;
    int i;

    if (p->len1 > 0) {
        dst = p->dst1;
        for (i = 0; i < p->len1; i++) {
            dst[i] = p->buf1[i];
        }
    }
    if (p->len2 > 0) {
        dst = p->dst2;
        for (i = 0; i < p->len2; i++) {
            dst[i] = p->buf2[i];
        }
    }
    _sceCd_callback_end((void *)&sceCdCbfunc_num);
}

void _sceCdSemaInit(void)
{
    struct SemaParam sp;
    if (cdvd_sema_a != -1 && cdvd_sema_b != -1)
        return;
    sp.option = 0;
    sp.initCount = 1;
    sp.maxCount = 1;
    cdvd_sema_a = CreateSema(&sp);
    cdvd_sema_b = CreateSema(&sp);
    sp.initCount = 0;
    cdvd_cb_sema = CreateSema(&sp);
    cdvd_cb_state = 0;
}

void _sceCdSemaExit(void)
{
    if (cdvd_cb_thread) {
        sceCdCbfunc_num = -1;
        SignalSema(cdvd_cb_sema);
    }
    DeleteSema(cdvd_sema_a);
    DeleteSema(cdvd_sema_b);
    DeleteSema(cdvd_cb_sema);
    DIntr();
    sceSifRemoveCmdHandler(0x80000012);
    EIntr();
}
