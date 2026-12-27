/* PlayStation 2 EE kernel library (libkernl:sifcmd). */
#include <eekernel.h>
#include <eeregs.h>
#include <sif.h>
#include <sifcmd.h>
#include "ee_hw.h"

#define SIF_CMDM_INTR 0x01
#define SIF_CMDM_WBDC 0x04
#define SIF_DMA_ERT   0x40

struct SifCmdState {
    void *receive;
    void *receiveAux;
    void *iopBuffer;
    sceSifCmdData *system;
    int systemCount;
    sceSifCmdData *user;
    int userCount;
    u_int *sregs;
};

static int sif_init_flag = 0;
static u_char sif_recv_buf[128] __attribute__((aligned(64), section(".bss"))) = {0};
static u_char sif_recv_aux[64] __attribute__((aligned(64), section(".bss"))) = {0};
static sceSifCmdCSData sif_cs_data __attribute__((aligned(16), section(".bss"))) = {0};
static int sif_dmac_id __attribute__((section(".bss"))) = 0;
static struct SifCmdState sif_cmd_state __attribute__((section(".bss"))) = {0};
static sceSifCmdData sif_sys_table[32] __attribute__((aligned(64)));
static u_int sif_sregs[32];

static void set_sreg(void *p, void *q)
{
    sceSifCmdSRData *pkt = (sceSifCmdSRData *)p;
    struct SifCmdState *st = (struct SifCmdState *)q;
    st->sregs[pkt->index] = pkt->value;
}

static void change_saddr(void *p, void *q)
{
    sceSifCmdCSData *pkt = (sceSifCmdCSData *)p;
    struct SifCmdState *st = (struct SifCmdState *)q;
    st->iopBuffer = pkt->newaddr;
}

u_int sceSifGetSreg(int index)
{
    return sif_sregs[index];
}

u_int sceSifSetSreg(int index, u_int value)
{
    return sif_sregs[index] = value;
}

struct SifCmdState *sceSifGetDataTable(void)
{
    return &sif_cmd_state;
}

int sif_cmd_int_handler(int channel);

void sceSifInitCmd(void)
{
    sceSifCmdData *cmd;
    int i;

    DI();
    if (sif_init_flag) {
        EI();
        return;
    }
    sif_init_flag = 1;
    sif_cmd_state.receive = (void *)((u_int)sif_recv_buf | 0x20000000);
    sif_cmd_state.receiveAux = (void *)((u_int)sif_recv_aux | 0x20000000);
    sif_cmd_state.iopBuffer = 0;
    sif_cmd_state.system = sif_sys_table;
    sif_cmd_state.systemCount = 32;
    sif_cmd_state.user = 0;
    sif_cmd_state.userCount = 0;
    sif_cmd_state.sregs = sif_sregs;

    cmd = sif_cmd_state.system;
    for (i = 0; i < 32; ++i, ++cmd) {
        cmd->func = 0;
        cmd->data = 0;
    }
    for (i = 31; i >= 0; --i)
        sif_sregs[i] = 0;
    sif_sys_table[0].func = change_saddr;
    sif_sys_table[0].data = &sif_cmd_state;
    sif_sys_table[1].func = set_sreg;
    sif_sys_table[1].data = &sif_cmd_state;

    i = D_STAT_CIS5_M;
    EI();
    FlushCache(0);
    if (*D_STAT & i)
        *D_STAT = i;
    if (!(*D5_CHCR & D_CHCR_STR_M))
        sceSifSetDChain();
    sif_dmac_id = AddDmacHandler(5, sif_cmd_int_handler, 0);
    EnableDmac(5);

    sif_cmd_state.iopBuffer = (void *)sceSifGetReg(SIF_CMDI_SYSTEM);
    if (sif_cmd_state.iopBuffer) {
        sif_cs_data.newaddr = sif_recv_buf;
        sceSifSendCmd(SIF_CMDC_CHANGE_SADDR, &sif_cs_data, sizeof(sif_cs_data), 0, 0, 0);
        return;
    }

    while (!(sceSifGetReg(SIF_SMFLG) & SIF_CMD_FLG))
        ;
    sif_cmd_state.iopBuffer = (void *)sceSifGetReg(SIF_SMCOM);
    sceSifSetReg(SIF_CMDI_SYSTEM, (u_int)sif_cmd_state.iopBuffer);
    sceSifSetReg(SIF_CMDI_SYSTEM | 1, (u_int)&sif_cmd_state);
    sif_cs_data.newaddr = sif_recv_buf;
    sif_cs_data.chdr.opt = 0;
    sceSifSendCmd(SIF_CMDC_INIT_CMD, &sif_cs_data, sizeof(sif_cs_data), 0, 0, 0);
}

void sceSifExitCmd(void)
{
    DisableDmac(5);
    RemoveDmacHandler(5, sif_dmac_id);
    sif_init_flag = 0;
}

sceSifCmdData *sceSifSetCmdBuffer(sceSifCmdData *table, int count)
{
    sceSifCmdData *old = sif_cmd_state.user;
    sif_cmd_state.user = table;
    sif_cmd_state.userCount = count;
    return old;
}

sceSifCmdData *sceSifSetSysCmdBuffer(sceSifCmdData *table, int count)
{
    sceSifCmdData *old = sif_cmd_state.system;
    sif_cmd_state.system = table;
    sif_cmd_state.systemCount = count;
    return old;
}

void sceSifAddCmdHandler(u_int command, sceSifCmdHandler handler, void *data)
{
    if (command & SIF_CMDI_SYSTEM) {
        sif_cmd_state.system[command & ~SIF_CMDI_SYSTEM].func = handler;
        sif_cmd_state.system[command & ~SIF_CMDI_SYSTEM].data = data;
    } else {
        sif_cmd_state.user[command].func = handler;
        sif_cmd_state.user[command].data = data;
    }
}

void sceSifRemoveCmdHandler(u_int command)
{
    if (command & SIF_CMDI_SYSTEM) {
        sif_cmd_state.system[command & ~SIF_CMDI_SYSTEM].func = 0;
    } else {
        sif_cmd_state.user[command].func = 0;
    }
}

static u_int send_cmd_internal(u_int command, int mode, void *packet, int packetSize,
                               void *src, void *dest, int size)
{
    sceSifDmaData dma[2];
    sceSifCmdHdr *header;
    int count;

    if (packetSize < 16 || packetSize > 112)
        return 0;

    header = (sceSifCmdHdr *)packet;
    count = 0;
    if (size > 0) {
        dma[count].data = (u_int)src;
        dma[count].addr = (u_int)dest;
        dma[count].size = size;
        dma[count].mode = 0;
        ++count;
        header->dsize = size;
        header->daddr = (u_int)dest;
        if (mode & SIF_CMDM_WBDC)
            sceSifWriteBackDCache(src, size);
    } else {
        header->dsize = 0;
        header->daddr = 0;
    }

    header->psize = packetSize;
    header->fcode = command;
    dma[count].data = (u_int)packet;
    dma[count].addr = (u_int)sif_cmd_state.iopBuffer;
    dma[count].size = packetSize;
    dma[count].mode = SIF_DMA_ERT | SIF_DMA_INT_O;
    ++count;
    sceSifWriteBackDCache(packet, packetSize);
    if (mode & SIF_CMDM_INTR)
        return isceSifSetDma(dma, count);
    return sceSifSetDma(dma, count);
}

u_int sceSifSendCmd(u_int command, void *packet, int packetSize,
                    void *src, void *dest, int size)
{
    return send_cmd_internal(command, 0, packet, packetSize, src, dest, size);
}

u_int isceSifSendCmd(u_int command, void *packet, int packetSize,
                     void *src, void *dest, int size)
{
    return send_cmd_internal(command, SIF_CMDM_INTR, packet, packetSize, src, dest, size);
}

int sif_cmd_int_handler(int channel)
{
    u_long128 packet[7];
    u_long128 *src;
    struct SifCmdState *state = &sif_cmd_state;
    volatile sceSifCmdHdr *header;
    sceSifCmdHandler handler;
    int n, i;

    EI();
    header = (volatile sceSifCmdHdr *)state->receive;
    n = header->psize;
    if (!n)
        return 0;
    n = (n + 15) / 16;
    header->psize = 0;
    src = (u_long128 *)header;
    for (i = 0; i < n; ++i)
        packet[i] = *src++;

    isceSifSetDChain();
    header = (sceSifCmdHdr *)packet;
    if (header->fcode & SIF_CMDI_SYSTEM) {
        n = header->fcode & ~SIF_CMDI_SYSTEM;
        if (n < state->systemCount) {
            handler = state->system[n].func;
            if (handler)
                handler(packet, state->system[n].data);
        }
    } else {
        n = header->fcode;
        if (n < state->userCount) {
            handler = state->user[n].func;
            if (handler)
                handler(packet, state->user[n].data);
        }
    }
    ee_sync_l();
    ee_ei();
    return 0;
}
