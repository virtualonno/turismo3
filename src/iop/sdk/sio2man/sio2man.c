#include "iop/dmacman.h"
#include "iop/intrman.h"
#include "iop/loadcore.h"
#include "iop/sio2man.h"
#include "iop/stdio.h"
#include "iop/sysclib.h"
#include "iop/thbase.h"
#include "iop/thevent.h"

#define SIO2_REG_SEND3_BASE     0xbf808200
#define SIO2_REG_SEND1_BASE     0xbf808240
#define SIO2_REG_SEND2_BASE     0xbf808244
#define SIO2_REG_DATA_OUT       0xbf808260
#define SIO2_REG_DATA_IN        0xbf808264
#define SIO2_REG_CTRL           0xbf808268
#define SIO2_REG_STAT6C         0xbf80826c
#define SIO2_REG_STAT70         0xbf808270
#define SIO2_REG_STAT74         0xbf808274
#define SIO2_REG_UNKN78         0xbf808278
#define SIO2_REG_UNKN7C         0xbf80827c
#define SIO2_REG_STAT           0xbf808280

#define EF_PAD_START            0x0001
#define EF_PAD_READY            0x0002
#define EF_MC_START             0x0004
#define EF_MC_READY             0x0008
#define EF_MTAP_START           0x0010
#define EF_MTAP_READY           0x0020
#define EF_RM_START             0x0040
#define EF_RM_READY             0x0080
#define EF_UNK_START            0x0100
#define EF_UNK_READY            0x0200
#define EF_TRANSFER_START       0x0400
#define EF_TRANSFER_DONE        0x0800
#define EF_TRANSFER_RESET       0x1000
#define EF_INTR_DONE            0x2000

#define EF_CLIENT_START_MASK    (EF_PAD_START | EF_MC_START | EF_MTAP_START | EF_RM_START | EF_UNK_START)
#define EF_TRANSFER_WAIT_MASK   (EF_TRANSFER_START | EF_TRANSFER_RESET)

#define SIO2_THREAD_STACK_SIZE  0x2000
#define SIO2_THREAD_DEFAULT_PRI 16
#define SIO2_THREAD_MIN_PRI     9
#define SIO2_THREAD_MAX_PRI     123

struct sio2_state {
    u_int reserved0;
    int evfid;
    int thid;
    int thpri;
    sio2_transfer_data_t *td;
    sio2_mtap_change_slot_cb_t mtap_change_slot_cb;
    sio2_mtap_get_slot_max_cb_t mtap_get_slot_max_cb;
    sio2_mtap_get_slot_max2_cb_t mtap_get_slot_max2_cb;
    sio2_mtap_update_slots_cb_t mtap_update_slots_cb;
};

char _sio2man_version[16] = "PsIIsio2man 2200";

ModuleInfo Module = { "sio2man", SIO2MAN_MODULE_VERSION };

extern struct export_table _exp_sio2man;

static int s_initialized = 0;
static struct sio2_state g_sio2;

static void sio2_dprintf(const char *fmt, ...)
{
    (void)fmt;
}

void sio2_ctrl_set(u_int val)
{
    *(volatile u_int *)SIO2_REG_CTRL = val;
}

u_int sio2_ctrl_get(void)
{
    return *(volatile u_int *)SIO2_REG_CTRL;
}

u_int sio2_stat6c_get(void)
{
    return *(volatile u_int *)SIO2_REG_STAT6C;
}

void sio2_portN_ctrl1_set(int port, u_int val)
{
    *(u_int *)(SIO2_REG_SEND1_BASE + (port * 8)) = val;
}

u_int sio2_portN_ctrl1_get(int port)
{
    return *(u_int *)(SIO2_REG_SEND1_BASE + (port * 8));
}

void sio2_portN_ctrl2_set(int port, u_int val)
{
    *(u_int *)(SIO2_REG_SEND2_BASE + (port * 8)) = val;
}

u_int sio2_portN_ctrl2_get(int port)
{
    return *(u_int *)(SIO2_REG_SEND2_BASE + (port * 8));
}

u_int sio2_stat70_get(void)
{
    return *(volatile u_int *)SIO2_REG_STAT70;
}

void sio2_regN_set(int index, u_int val)
{
    *(u_int *)(SIO2_REG_SEND3_BASE + (index * 4)) = val;
}

u_int sio2_regN_get(int index)
{
    return *(u_int *)(SIO2_REG_SEND3_BASE + (index * 4));
}

u_int sio2_stat74_get(void)
{
    return *(volatile u_int *)SIO2_REG_STAT74;
}

void sio2_unkn78_set(u_int val)
{
    *(volatile u_int *)SIO2_REG_UNKN78 = val;
}

u_int sio2_unkn78_get(void)
{
    return *(volatile u_int *)SIO2_REG_UNKN78;
}

void sio2_unkn7c_set(u_int val)
{
    *(volatile u_int *)SIO2_REG_UNKN7C = val;
}

u_int sio2_unkn7c_get(void)
{
    return *(volatile u_int *)SIO2_REG_UNKN7C;
}

void sio2_data_out(u_char val)
{
    *(u_char *)SIO2_REG_DATA_OUT = val;
}

u_char sio2_data_in(void)
{
    return *(u_char *)SIO2_REG_DATA_IN;
}

void sio2_stat_set(u_int val)
{
    *(volatile u_int *)SIO2_REG_STAT = val;
}

u_int sio2_stat_get(void)
{
    return *(volatile u_int *)SIO2_REG_STAT;
}

static void sio2_hw_reset(void)
{
    sio2_ctrl_set(0x03bc);
}

static void sio2_hw_transfer_reset(void)
{
    u_int ctrl = sio2_ctrl_get();
    sio2_ctrl_set(ctrl | 0x0c);
}

static void sio2_setup_transfer(sio2_transfer_data_t *td)
{
    int i;

    for (i = 0; i < 4; i++) {
        sio2_portN_ctrl1_set(i, td->port_ctrl1[i]);
        sio2_portN_ctrl2_set(i, td->port_ctrl2[i]);
    }

    for (i = 0; i < 16; i++) {
        sio2_regN_set(i, td->regdata[i]);
    }

    for (i = 0; i < td->in_size; i++) {
        sio2_data_out(td->in[i]);
    }

    if (td->in_dma.addr != NULL) {
        sceDmacRequest(IOP_DMAC_SIO2in, td->in_dma.addr, td->in_dma.size, td->in_dma.count, DMAC_FROM_MEM);
        sceDmacTransfer(IOP_DMAC_SIO2in);
    }

    if (td->out_dma.addr != NULL) {
        sceDmacRequest(IOP_DMAC_SIO2out, td->out_dma.addr, td->out_dma.size, td->out_dma.count, DMAC_TO_MEM);
        sceDmacTransfer(IOP_DMAC_SIO2out);
    }
}

static void sio2_hw_transfer_start(void)
{
    u_int ctrl = sio2_ctrl_get();
    sio2_ctrl_set(ctrl | 0x01);
}

static void sio2_read_response(sio2_transfer_data_t *td)
{
    int i;

    td->stat6c = sio2_stat6c_get();
    td->stat70 = sio2_stat70_get();
    td->stat74 = sio2_stat74_get();

    for (i = 0; i < td->out_size; i++) {
        td->out[i] = sio2_data_in();
    }
}

static void sio2_thread(void *arg)
{
    u_long resbits;

    (void)arg;

    while (1) {
        WaitEventFlag(g_sio2.evfid, EF_CLIENT_START_MASK, WEF_OR, &resbits);
        if (resbits & EF_PAD_START) {
            ClearEventFlag(g_sio2.evfid, ~EF_PAD_START);
            SetEventFlag(g_sio2.evfid, EF_PAD_READY);
        } else if (resbits & EF_RM_START) {
            ClearEventFlag(g_sio2.evfid, ~EF_RM_START);
            SetEventFlag(g_sio2.evfid, EF_RM_READY);
        } else if (resbits & EF_UNK_START) {
            ClearEventFlag(g_sio2.evfid, ~EF_UNK_START);
            SetEventFlag(g_sio2.evfid, EF_UNK_READY);
        } else if (resbits & EF_MC_START) {
            ClearEventFlag(g_sio2.evfid, ~EF_MC_START);
            SetEventFlag(g_sio2.evfid, EF_MC_READY);
        } else if (resbits & EF_MTAP_START) {
            ClearEventFlag(g_sio2.evfid, ~EF_MTAP_START);
            SetEventFlag(g_sio2.evfid, EF_MTAP_READY);
        } else {
            sio2_dprintf("SIO2_BASIC_THREAD : why I wakeup ? %08lx\n", resbits);
            break;
        }

        while (1) {
            WaitEventFlag(g_sio2.evfid, EF_TRANSFER_WAIT_MASK, WEF_OR, &resbits);
            if (resbits & EF_TRANSFER_RESET) {
                ClearEventFlag(g_sio2.evfid, ~EF_TRANSFER_RESET);
                break;
            }
            ClearEventFlag(g_sio2.evfid, ~EF_TRANSFER_START);
            sio2_hw_transfer_reset();
            sio2_setup_transfer(g_sio2.td);
            sio2_hw_transfer_start();
            WaitEventFlag(g_sio2.evfid, EF_INTR_DONE, WEF_AND, NULL);
            ClearEventFlag(g_sio2.evfid, ~EF_INTR_DONE);
            sio2_read_response(g_sio2.td);
            SetEventFlag(g_sio2.evfid, EF_TRANSFER_DONE);
        }
    }
}

static int sio2_intr_handler(void *arg)
{
    struct sio2_state *ctx = (struct sio2_state *)arg;

    sio2_stat_set(sio2_stat_get());
    iSetEventFlag(ctx->evfid, EF_INTR_DONE);
    return 1;
}

static int sio2_create_event_flag(void)
{
    struct EventFlagParam param;

    param.attr = EA_MULTI;
    param.initPattern = 0;
    return CreateEventFlag(&param);
}

static int sio2_create_thread(void)
{
    struct ThreadParam param;

    param.attr = TH_C;
    param.entry = sio2_thread;
    param.stackSize = SIO2_THREAD_STACK_SIZE;
    param.initPriority = g_sio2.thpri;
    return CreateThread(&param);
}

int start(int argc, char *argv[])
{
    int i;
    int oldstat;

    if (RegisterLibraryEntries(&_exp_sio2man) != 0) {
        return NO_RESIDENT_END;
    }

    if (s_initialized != 0) {
        return NO_RESIDENT_END;
    }
    s_initialized = 1;

    g_sio2.thpri = SIO2_THREAD_DEFAULT_PRI;

    for (i = 1; i < argc; i++) {
        if (strncmp("thpri=", argv[i], 6) == 0) {
            int pri = -1;
            char *p = argv[i] + 6;
            if (isdigit(*p)) {
                pri = strtol(p, NULL, 10);
            }
            if (pri < SIO2_THREAD_MIN_PRI || pri > SIO2_THREAD_MAX_PRI) {
                printf("SIO2MAN:invalid priority_main %d\n", pri);
                return NO_RESIDENT_END;
            }
            g_sio2.thpri = pri;
        }
    }

    g_sio2.mtap_change_slot_cb = NULL;
    g_sio2.mtap_get_slot_max_cb = NULL;
    g_sio2.mtap_get_slot_max2_cb = NULL;
    g_sio2.mtap_update_slots_cb = NULL;

    sio2_hw_reset();
    g_sio2.evfid = sio2_create_event_flag();
    g_sio2.thid = sio2_create_thread();

    CpuSuspendIntr(&oldstat);
    RegisterIntrHandler(IOP_IRQ_SIO2, 1, sio2_intr_handler, &g_sio2);
    EnableIntr(IOP_IRQ_SIO2);
    CpuResumeIntr(oldstat);

    sceSetDMAPriority(IOP_DMAC_SIO2in, 3);
    sceSetDMAPriority(IOP_DMAC_SIO2out, 3);
    sceEnableDMAChannel(IOP_DMAC_SIO2in);
    sceEnableDMAChannel(IOP_DMAC_SIO2out);

    StartThread(g_sio2.thid, NULL);
    return RESIDENT_END;
}

void sio2_shutdown(void)
{
    int oldstat;

    GetThreadId();

    CpuSuspendIntr(&oldstat);
    DisableIntr(IOP_IRQ_SIO2, NULL);
    ReleaseIntrHandler(IOP_IRQ_SIO2);
    CpuResumeIntr(oldstat);

    sceDisableDMAChannel(IOP_DMAC_SIO2in);
    sceDisableDMAChannel(IOP_DMAC_SIO2out);
}

void sio2_pad_transfer_init(void)
{
    SetEventFlag(g_sio2.evfid, EF_PAD_START);
    WaitEventFlag(g_sio2.evfid, EF_PAD_READY, WEF_AND, NULL);
    ClearEventFlag(g_sio2.evfid, ~EF_PAD_READY);
}

void sio2_mc_transfer_init(void)
{
    SetEventFlag(g_sio2.evfid, EF_MC_START);
    WaitEventFlag(g_sio2.evfid, EF_MC_READY, WEF_AND, NULL);
    ClearEventFlag(g_sio2.evfid, ~EF_MC_READY);
}

void sio2_mtap_transfer_init(void)
{
    SetEventFlag(g_sio2.evfid, EF_MTAP_START);
    WaitEventFlag(g_sio2.evfid, EF_MTAP_READY, WEF_AND, NULL);
    ClearEventFlag(g_sio2.evfid, ~EF_MTAP_READY);
}

void sio2_rm_transfer_init(void)
{
    SetEventFlag(g_sio2.evfid, EF_RM_START);
    WaitEventFlag(g_sio2.evfid, EF_RM_READY, WEF_AND, NULL);
    ClearEventFlag(g_sio2.evfid, ~EF_RM_READY);
}

void sio2_unk_transfer_init(void)
{
    SetEventFlag(g_sio2.evfid, EF_UNK_START);
    WaitEventFlag(g_sio2.evfid, EF_UNK_READY, WEF_AND, NULL);
    ClearEventFlag(g_sio2.evfid, ~EF_UNK_READY);
}

int sio2_transfer(sio2_transfer_data_t *td)
{
    g_sio2.td = td;
    SetEventFlag(g_sio2.evfid, EF_TRANSFER_START);
    WaitEventFlag(g_sio2.evfid, EF_TRANSFER_DONE, WEF_AND, NULL);
    ClearEventFlag(g_sio2.evfid, ~EF_TRANSFER_DONE);
    return 1;
}

void sio2_transfer_reset(void)
{
    SetEventFlag(g_sio2.evfid, EF_TRANSFER_RESET);
}

void sio2_mtap_change_slot_set(sio2_mtap_change_slot_cb_t cb)
{
    g_sio2.mtap_change_slot_cb = cb;
}

void sio2_mtap_get_slot_max_set(sio2_mtap_get_slot_max_cb_t cb)
{
    g_sio2.mtap_get_slot_max_cb = cb;
}

void sio2_mtap_get_slot_max2_set(sio2_mtap_get_slot_max2_cb_t cb)
{
    g_sio2.mtap_get_slot_max2_cb = cb;
}

void sio2_mtap_update_slots_set(sio2_mtap_update_slots_cb_t cb)
{
    g_sio2.mtap_update_slots_cb = cb;
}

int sio2_mtap_change_slot(int *arg)
{
    int i;
    int ret;

    if (g_sio2.mtap_change_slot_cb != NULL) {
        ret = g_sio2.mtap_change_slot_cb(arg);
    } else {
        ret = 1;
        for (i = 0; i < 4; i++) {
            if (arg[i] == 0 || arg[i] == -1) {
                arg[i + 4] = 1;
            } else {
                arg[i + 4] = 0;
                ret = 0;
            }
        }
    }
    return ret;
}

int sio2_mtap_get_slot_max(int port)
{
    if (g_sio2.mtap_get_slot_max_cb != NULL) {
        return g_sio2.mtap_get_slot_max_cb(port);
    }
    return 1;
}

int sio2_mtap_get_slot_max2(int port)
{
    if (g_sio2.mtap_get_slot_max2_cb != NULL) {
        return g_sio2.mtap_get_slot_max2_cb(port);
    }
    return 1;
}

void sio2_mtap_update_slots(void)
{
    if (g_sio2.mtap_update_slots_cb != NULL) {
        g_sio2.mtap_update_slots_cb();
    }
}
