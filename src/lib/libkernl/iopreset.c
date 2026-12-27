/* PlayStation 2 EE kernel library (libkernl:iopreset). */
#include <sif.h>
#include <sifcmd.h>
#include <sifrpc.h>
#include <sifdev.h>

extern int printf__6pdistdPCce(const char *, ...);
extern void sceResetttyinit(void);

struct ResetPacket {
    unsigned long psize : 8;
    unsigned long dsize : 24;
    unsigned int daddr;
    unsigned int fcode, opt;
    int size, flag;
    char arg[80];
};

struct ResetPacket iopResetPacket __attribute__((aligned(64), section(".bss"))) = {0};

int sceSifResetIop(const char *arg, int flag)
{
    sceSifDmaData dma;
    unsigned int address;
    int i;

    sceSifStopDma();
    address = sceSifGetReg(0x80000000);
    iopResetPacket.flag = flag;
    for (i = 0; arg[i]; ++i)
        iopResetPacket.arg[i] = arg[i];
    iopResetPacket.size = i;
    iopResetPacket.daddr = 0;
    iopResetPacket.fcode = SIF_CMDC_RESET_CMD;
    iopResetPacket.dsize = 0;
    iopResetPacket.psize = sizeof(iopResetPacket);
    dma.data = (unsigned int)&iopResetPacket;
    dma.addr = address;
    dma.size = sizeof(iopResetPacket);
    dma.mode = SIF_DMA_ERT | SIF_DMA_INT_O;
    sceSifWriteBackDCache(&iopResetPacket, sizeof(iopResetPacket));
    if (sceSifSetDma(&dma, 1)) {
        sceSifSetReg(SIF_SMFLG, 0x10000);
        sceSifSetReg(SIF_SMFLG, SIF_CMD_FLG);
        sceSifSetReg(0x80000002, 0);
        sceSifSetReg(0x80000000, 0);
        return 1;
    }
    return 0;
}

int sceSifIsAliveIop(void)
{
    if (sceSifGetReg(SIF_SMFLG) & 0x10000)
        return 1;
    return 0;
}

int sceSifSyncIop(void)
{
    if (sceSifGetReg(SIF_SMFLG) & 0x40000) {
        sceSifSetReg(SIF_SMFLG, 0x40000);
        sceResetttyinit();
        return 1;
    }
    return 0;
}

int sceSifRebootIop(const char *arg)
{
    char command[80];
    const char *prefix = "rom0:UDNL ";
    const char *scan = arg;
    char *out;

    while (*scan)
        ++scan;
    if (sizeof("rom0:UDNL ") + (unsigned int)scan - (unsigned int)arg > sizeof(command)) {
        printf__6pdistdPCce("too long parameter '%s'\n", arg);
        return 0;
    }
    sceSifInitRpc(0);
    sceSifExitRpc();
    out = command;
    while (*prefix)
        *out++ = *prefix++;
    while (*arg)
        *out++ = *arg++;
    *out = 0;
    return sceSifResetIop(command, 0);
}
