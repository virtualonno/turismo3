/* libpad as the loader and CORE link it: unlike the shared SDK variant, this
 * build enables warnings at startup and alternates 32-byte transfers between
 * two IOP buffers. */
#include <eekernel.h>
#include <sif.h>
#include <sifrpc.h>
#include <libpad.h>
#include <string.h>
#include "core/lib/pad_port.h"
#include "core/lib/pdistd_print.h"

char padLibraryTag[16] = "PsIIlibpad  2200";
static int isInit = 0;
static int warningLevel = 1;
static sceSifClientData padsif[2] __attribute__((aligned(64)));
static PadPortSlot PadData[2][4];
static int padWork[2][4][16] __attribute__((aligned(64)));
static int buffer[32] __attribute__((aligned(64)));

static void _send_to_iop(int port, int slot);
static int scePadInit2(int mode);
static int scePadGetModVersion(void);

static void _send_to_iop(int port, int slot)
{
    sceSifDmaData dma[16];
    int *work = PadData[port][slot].work;
    int id;
    unsigned char *addr;

    if (sceSifDmaStat(PadData[port][slot].dmaId) >= 0) {
        if (warningLevel)
            printf("libpad: sceSifSetDma faild\n");
        return;
    }
    ++work[0];
    addr = (unsigned char *)PadData[port][slot].iopAddress + ((work[0] & 1) << 5);
    SyncDCache(work, (char *)work + 32);
    dma[0].data = (u_int)work;
    dma[0].addr = (u_int)addr;
    dma[0].size = 32;
    dma[0].mode = 0;
    id = sceSifSetDma(dma, 1);
    if (!id && warningLevel)
        printf("libpad: sceSifSetDma faild\n");
    PadData[port][slot].dmaId = id;
}

int scePadInit(int mode)
{
    int ver;
    int major;
    int i;

    if (sizeof(PadFrame) != 128)
        printf("libpad: tPadDma Structure Invalid\n");
    isInit = 1;
    while (sceSifBindRpc(&padsif[0], 0x80000100, 0), padsif[0].serve == 0) {
        i = 0x10000;
        while (i--) {
        }
    }
    while (sceSifBindRpc(&padsif[1], 0x80000101, 0), padsif[1].serve == 0) {
        i = 0x10000;
        while (i--) {
        }
    }
    ver = scePadGetModVersion();
    major = ver >> 8;
    if (major != 4) {
        if (warningLevel != 0) {
            printf("libpad: Module version mismatch ");
            printf("[libpad.a = %d.%d, padman.irx = %d.%d]\n", 4, 0, major, ver & 0xff);
        }
        return 0;
    }
    return scePadInit2(mode);
}

static int scePadInit2(int mode)
{
    int i;

    for (i = 0; i < 4; i++) {
        PadData[0][i].open = 0;
        PadData[0][i].resetWords[1] = 0;
        PadData[0][i].resetWords[0] = 0;
        PadData[1][i].open = 0;
        PadData[1][i].resetWords[1] = 0;
        PadData[1][i].resetWords[0] = 0;
    }
    buffer[0] = 16;
    buffer[4] = 0;
    if (sceSifCallRpc(padsif, 1, 0, buffer, 128, buffer, 128, 0, 0) < 0) {
        return 0;
    }
    return buffer[3];
}

int scePadEnd(void)
{
    buffer[0] = 15;
    if (sceSifCallRpc(padsif, 1, 0, buffer, 128, buffer, 128, 0, 0) < 0) {
        return 0;
    }
    if (buffer[3] == 1) {
        isInit = 0;
    }
    return buffer[3];
}

int scePadPortOpen(int port, int slot, u_long128 *addr)
{
    int i;
    PadFrame *p;
    PadFrame *frame = (PadFrame *)addr;
    int *work;

    if ((unsigned int)frame & 0x3f) {
        if (warningLevel != 0) {
            printf("libpad: buffer addr is not 64 byte align. %08x\n", frame);
        }
        return 0;
    }
    if (PadData[port][slot].open == 1) {
        if (warningLevel != 0) {
            printf("libpad: pad port is already open [%d][%d]\n", port, slot);
        }
        return 0;
    }
    for (i = 0, p = frame; i < 2; i++, p++) {
        p->count = 0;
        p->state = scePadStateExecCmd;
        p->reqState = scePadReqStateBusy;
        p->reportValid = 0;
        memset(p, 0xff, 32);
        p->reportSize = 0;
    }
    buffer[0] = 1;
    buffer[1] = port;
    buffer[2] = slot;
    buffer[4] = (int)frame;
    if (sceSifCallRpc(padsif, 1, 0, buffer, 128, buffer, 128, 0, 0) < 0) {
        return 0;
    }
    work = padWork[port][slot];
    PadData[port][slot].open = 1;
    PadData[port][slot].dma = frame;
    PadData[port][slot].iopAddress = ((PadOpenReply *)buffer)->iopAddress;
    PadData[port][slot].work = work;
    work[0] = 0;
    PadData[port][slot].dmaId = 0;
    return buffer[3];
}

int scePadPortClose(int port, int slot)
{
    if (!PadData[port][slot].open)
        return 0;
    buffer[0] = 14;
    buffer[1] = port;
    buffer[2] = slot;
    buffer[4] = 1;
    if (sceSifCallRpc(padsif, 1, 0, buffer, 128, buffer, 128, 0, 0) < 0)
        return 0;
    PadData[port][slot].open = 0;
    return buffer[3];
}

static PadFrame *scePadGetDmaStr(int port, int slot)
{
    PadFrame *p = PadData[port][slot].dma;
    int i;

    SyncDCache(p, (char *)p + 256);
    i = p[0].count < p[1].count;
    return &p[i];
}

int scePadGetFrameCount(int port, int slot)
{
    if (!PadData[port][slot].open)
        return 0;
    return scePadGetDmaStr(port, slot)->count;
}

int scePadRead(int port, int slot, unsigned char *rdata)
{
    PadFrame *p;

    if (PadData[port][slot].open == 0) {
        return 0;
    }
    p = scePadGetDmaStr(port, slot);
    memcpy(rdata, p, p->reportSize);
    return p->reportSize;
}

int scePadGetState(int port, int slot)
{
    PadFrame *f;

    if (PadData[port][slot].open == 0) {
        return 99;
    }
    f = scePadGetDmaStr(port, slot);
    if (f->state == scePadStateStable) {
        if (f->reqState == scePadReqStateBusy) {
            return scePadStateExecCmd;
        }
    }
    return f->state;
}

void scePadStateIntToStr(int id, char *out)
{
    static const char *PadStateStr[8] = {
        "DISCONNECT", "", "FINDCTP1", "", "", "EXECCMD", "STABLE", "ERROR"
    };

    if ((unsigned int)id < 8) {
        strcpy(out, PadStateStr[id]);
        return;
    }
    strcpy(out, "");
}

static int scePadSetReqState(int port, int slot, int state)
{
    if (PadData[port][slot].open == 0) {
        return 0;
    }
    scePadGetDmaStr(port, slot)->reqState = state;
    return 1;
}

int scePadGetReqState(int port, int slot)
{
    if (PadData[port][slot].open == 0) {
        return 0;
    }
    return scePadGetDmaStr(port, slot)->reqState;
}

void scePadReqStateIntToStr(int id, char *out)
{
    static const char *ReqStateStr[4] = {
        "COMPLETE", "FAILED", "BUSY", 0
    };

    if ((unsigned int)id < 4) {
        strcpy(out, ReqStateStr[id]);
        return;
    }
    strcpy(out, "");
}

int scePadInfoAct(int port, int slot, int idx, int term)
{
    PadFrame *p;

    if (PadData[port][slot].open == 0) {
        return 0;
    }
    p = scePadGetDmaStr(port, slot);
    if (p->ok != 1) {
        return 0;
    }
    if (p->modeOk < 2) {
        return 0;
    }
    if (idx >= p->nActuators) {
        return 0;
    }
    if (idx == -1) {
        return p->nActuators;
    }
    switch (term) {
    case 1:
        return p->actuators[idx][0];
    case 2:
        return p->actuators[idx][1];
    case 3:
        return p->actuators[idx][2];
    case 4:
        return p->actuators[idx][3];
    }
    return 0;
}

int scePadInfoComb(int port, int slot, int idx, int term)
{
    PadFrame *p;

    if (PadData[port][slot].open == 0) {
        return 0;
    }
    p = scePadGetDmaStr(port, slot);
    if (p->ok != 1) {
        return 0;
    }
    if (p->modeOk < 2) {
        return 0;
    }
    if (idx == -1) {
        return p->nCombinations;
    }
    if (idx >= p->nCombinations) {
        return 0;
    }
    switch (term) {
    case -1:
        return p->combinations[idx][0];
    case 0:
        return p->combinations[idx][1];
    case 1:
        return p->combinations[idx][2];
    case 2:
        return p->combinations[idx][3];
    }
    return 0;
}

int scePadInfoMode(int port, int slot, int term, int offs)
{
    PadFrame *p;

    if (PadData[port][slot].open == 0) {
        return 0;
    }
    p = scePadGetDmaStr(port, slot);
    if (p->ok != 1) {
        return 0;
    }
    if (p->reqState == scePadReqStateBusy) {
        return 0;
    }
    switch (term) {
    case 1:
        if (p->modeCurId == 0xf3) {
            return 0;
        }
        return p->modeCurId >> 4;
    case 2:
        if (p->modeOk == 1) {
            return 0;
        }
        return p->modeTbl[p->modeCurOffs];
    case 3:
        if (p->modeOk == 1) {
            return 0;
        }
        return p->modeCurOffs;
    case 4:
        if (p->modeOk == 1) {
            return 0;
        }
        if (offs == -1) {
            return p->nModeTbl;
        }
        if (offs >= p->nModeTbl) {
            return 0;
        }
        return p->modeTbl[offs];
    }
    return 0;
}

int scePadSetMainMode(int port, int slot, int mode, int lock)
{
    buffer[0] = 6;
    buffer[1] = port;
    buffer[2] = slot;
    buffer[3] = mode;
    buffer[4] = lock;
    if (sceSifCallRpc(padsif, 1, 0, buffer, 128, buffer, 128, 0, 0) < 0)
        return 0;
    if (buffer[5] == 1)
        scePadSetReqState(port, slot, scePadReqStateBusy);
    return buffer[5];
}

int scePadSetActDirect(int port, int slot, const unsigned char *data)
{
    int i;
    int *work;
    unsigned char *dst;

    if (scePadGetDmaStr(port, slot)->ok != 1) {
        return 0;
    }
    work = PadData[port][slot].work;
    dst = (unsigned char *)&work[3];
    for (i = 0; i < 6; i++) {
        dst[i] = data[i];
    }
    work[2] = 6;
    work[1] = 1;
    _send_to_iop(port, slot);
    return 1;
}

int scePadSetActAlign(int port, int slot, const unsigned char *data)
{
    int i;
    int *buf = buffer;
    unsigned char *p;

    buf[0] = 8;
    buf[1] = port;
    buf[2] = slot;
    p = (unsigned char *)&buf[3];
    for (i = 0; i < 6; i++) {
        p[i] = data[i];
    }
    if (sceSifCallRpc(padsif, 1, 0, buf, 128, buf, 128, 0, 0) < 0) {
        return 0;
    }
    if (buf[5] == 1) {
        scePadSetReqState(port, slot, scePadReqStateBusy);
    }
    return buf[5];
}

static int scePadGetButtonMask(int port, int slot)
{
    PadFrame *p;

    if (PadData[port][slot].open == 0) {
        return 0;
    }
    p = scePadGetDmaStr(port, slot);
    if (p->ok != 1) {
        return 0;
    }
    if (p->modeOk < 2) {
        return 0;
    }
    if (p->model < 2) {
        return 0;
    }
    return (long)p->buttonMask[0] + ((long)p->buttonMask[1] << 8) + ((long)p->buttonMask[2] << 16) + ((long)p->buttonMask[3] << 24);
}

static int scePadSetButtonInfo(int port, int slot, int info)
{
    buffer[0] = 10;
    buffer[1] = port;
    buffer[2] = slot;
    buffer[3] = info;
    if (sceSifCallRpc(padsif, 1, 0, buffer, 128, buffer, 128, 0, 0) < 0) {
        return 0;
    }
    if (buffer[4] == 1) {
        scePadSetReqState(port, slot, scePadReqStateBusy);
    }
    return buffer[4];
}

int scePadInfoPressMode(int port, int slot)
{
    if (PadData[port][slot].open == 0) {
        return 0;
    }
    return scePadGetButtonMask(port, slot) == 0x3ffff;
}

int scePadEnterPressMode(int port, int slot)
{
    if (PadData[port][slot].open == 0) {
        return 0;
    }
    return scePadSetButtonInfo(port, slot, 0xfff);
}

int scePadExitPressMode(int port, int slot)
{
    if (PadData[port][slot].open == 0) {
        return 0;
    }
    return scePadSetButtonInfo(port, slot, 0);
}

static int scePadSetVrefParam(int port, int slot, const unsigned char *param)
{
    buffer[0] = 11;
    buffer[1] = port;
    buffer[2] = slot;
    __builtin_memcpy(&buffer[3], param, 12);
    if (sceSifCallRpc(padsif, 1, 0, buffer, 128, buffer, 128, 0, 0) < 0) {
        return 0;
    }
    if (buffer[7] == 1) {
        scePadSetReqState(port, slot, scePadReqStateBusy);
    }
    return buffer[7];
}

int scePadGetPortMax(void)
{
    buffer[0] = 12;
    if (sceSifCallRpc(padsif, 1, 0, buffer, 128, buffer, 128, 0, 0) < 0) {
        return 0;
    }
    return buffer[3];
}

int scePadGetSlotMax(int port)
{
    buffer[0] = 13;
    buffer[1] = port;
    if (sceSifCallRpc(padsif, 1, 0, buffer, 128, buffer, 128, 0, 0) < 0) {
        return 0;
    }
    return buffer[3];
}

static int scePadGetModVersion(void)
{
    buffer[0] = 18;
    if (sceSifCallRpc(padsif, 1, 0, buffer, 128, buffer, 128, 0, 0) < 0) {
        return 0;
    }
    return buffer[3];
}

int scePadSetWarningLevel(int val)
{
    buffer[0] = 20;
    buffer[1] = val;
    if (sceSifCallRpc(padsif, 1, 0, buffer, 128, buffer, 128, 0, 0) < 0) {
        return 0;
    }
    return buffer[2];
}
