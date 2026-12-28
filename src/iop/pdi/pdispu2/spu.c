#include "pdi/pdispu2/pdispu2_internal.h"

typedef struct SpdifState {
    int out;
    int copy;
    int media;
    int bypass;
} SpdifState;

static SpdifState s_spdif = { 1, 0, 0, 0 };
static int s_initCount = 0;

static int calcVolume(int a, int b, int c, int d) {
    a = (a * b) >> 15;
    a = (a * c) >> 15;
    a = (a * d) >> 15;
    if (a < -32768) {
        return -32768;
    }
    if (a > 32767) {
        return 32767;
    }
    return a;
}

void pdiSpuVolumeInit(PdiSpuVolume *vol) {
    vol->master = 0x8000;
    vol->left = 0x8000;
    vol->right = 0x8000;
    vol->scale = 0x8000;
    vol->gate = 0;
}

int pdiSpuVolumeGetLeft(const PdiSpuVolume *vol) {
    return calcVolume(vol->master, vol->left, vol->scale, vol->gate);
}

int pdiSpuVolumeGetRight(const PdiSpuVolume *vol) {
    return calcVolume(vol->master, vol->right, vol->scale, vol->gate);
}

void pdiSpuVolCtrlApply(PdiSpuVolCtrl *vc) {
    if (vc != NULL) {
        PdiSpuVolume *vol = vc->vol;
        void (*cb)(void *, PdiSpuVolume *) = vc->callback;
        void *arg = vc->arg;
        if (vol != NULL && cb != NULL) {
            cb(arg, vol);
        }
    }
}

static void volCtrlSetField(PdiSpuVolCtrl *vc, int value, int offset) {
    if (vc != NULL && vc->vol != NULL) {
        *(short *)((char *)vc->vol + offset) = value;
        pdiSpuVolCtrlApply(vc);
    }
}

void pdiSpuVolCtrlSetMaster(PdiSpuVolCtrl *vc, int value) {
    volCtrlSetField(vc, value, 0);
}

void pdiSpuVolCtrlSetLeft(PdiSpuVolCtrl *vc, int value) {
    volCtrlSetField(vc, value, 4);
}

void pdiSpuVolCtrlSetRight(PdiSpuVolCtrl *vc, int value) {
    volCtrlSetField(vc, value, 8);
}

void pdiSpuVolCtrlSetScale(PdiSpuVolCtrl *vc, int value) {
    volCtrlSetField(vc, value, 12);
}

void pdiSpuVolCtrlSetGate(PdiSpuVolCtrl *vc, int value) {
    volCtrlSetField(vc, value, 16);
}

void pdiSpuSetSpdifOut(int enable) {
    s_spdif.out = enable;
}

void pdiSpuSetSpdifCopyProtect(int prohibit) {
    s_spdif.copy = prohibit;
}

void pdiSpuSetSpdifMedia(int dvd) {
    s_spdif.media = dvd;
}

void pdiSpuSetSpdifBypass(int bypass) {
    s_spdif.bypass = bypass;
}

void pdiSpuApplySpdifMode(void) {
    int oldstat;
    SpdifState *sp = &s_spdif;
    int copy = (sp->copy == 1) ? SD_SPDIF_COPY_PROHIBIT : SD_SPDIF_COPY_NORMAL;
    int media = (sp->media == 1) ? SD_SPDIF_MEDIA_DVD : SD_SPDIF_MEDIA_CD;
    int out = SD_SPDIF_OUT_OFF;
    int enabled = sp->out;
    int bypass = sp->bypass;

    if (enabled != 0) {
        out = (bypass == 1) ? SD_SPDIF_OUT_BYPASS : SD_SPDIF_OUT_PCM;
    }

    CpuSuspendIntr(&oldstat);
    sceSdSetCoreAttr(SD_C_SPDIF_MODE, copy | media | out);
    CpuResumeIntr(oldstat);
}

u_int pdiSpuGetAddrSafe(int entry) {
    u_short e = (u_short)entry;
    u_int a;
    u_int b;

    do {
        a = sceSdGetAddr(e);
        b = sceSdGetAddr(e);
    } while (a != b);
    return a;
}

static void initHardware(void) {
    int c;
    int v;
    sceSdEffectAttr attr;

    EnableIntr(IOP_IRQ_DMA_SPU);
    EnableIntr(IOP_IRQ_DMA_SPU2);
    EnableIntr(IOP_IRQ_SPU);
    sceSdInit(0);

    sceSdSetParam(SD_P_MVOLL | 0, 0);
    sceSdSetParam(SD_P_MVOLR | 0, 0);
    sceSdSetParam(SD_P_MVOLL | 1, 0);
    sceSdSetParam(SD_P_MVOLR | 1, 0);
    DelayThread(1000);

    sceSdSetAddr(SD_A_ESA | 0, 0x1d8800);
    sceSdSetAddr(SD_A_EEA | 0, 0x1dffff);
    sceSdSetAddr(SD_A_ESA | 1, 0x1f8800);
    sceSdSetAddr(SD_A_EEA | 1, 0x1fffff);
    sceSdClearEffectWorkArea(0, 0, SD_REV_MODE_STUDIO_C);
    sceSdClearEffectWorkArea(1, 0, SD_REV_MODE_STUDIO_C);

    for (c = 0; c < 2; c++) {
        attr.core = c;
        attr.mode = 0;
        attr.depth_L = 0;
        attr.depth_R = 0;
        attr.delay = 0;
        attr.feedback = 0;
        sceSdSetEffectAttr(c, &attr);
    }

    for (c = 0; c < 2; c++) {
        u_short core = c;
        for (v = 0; v < 24; v++) {
            u_short vc = v << 1;
            vc |= core;
            sceSdSetParam(vc | SD_VP_VOLL, 0);
            sceSdSetParam(vc | SD_VP_VOLR, 0);
        }
        sceSdSetSwitch(core | SD_S_PMON, 0);
        sceSdSetSwitch(core | SD_S_NON, 0);
        sceSdSetSwitch(core | SD_S_VMIXL, 0xffffff);
        sceSdSetSwitch(core | SD_S_VMIXR, 0xffffff);
        sceSdSetSwitch(core | SD_S_VMIXEL, 0);
        sceSdSetSwitch(core | SD_S_VMIXER, 0);
        sceSdSetParam(core | SD_P_MMIX, (c != 0) ? 4044 : 4032);
        sceSdSetParam(core | SD_P_EVOLL, 32767);
        sceSdSetParam(core | SD_P_EVOLR, 32767);
        sceSdSetParam(core | SD_P_AVOLL, (c != 0) ? 32767 : 0);
        sceSdSetParam(core | SD_P_AVOLR, (c != 0) ? 32767 : 0);
        sceSdSetParam(core | SD_P_BVOLL, 0);
        sceSdSetParam(core | SD_P_BVOLR, 0);
    }

    DelayThread(1000);
    sceSdSetParam(SD_P_MVOLL | 0, 16383);
    sceSdSetParam(SD_P_MVOLR | 0, 16383);
    sceSdSetParam(SD_P_MVOLL | 1, 16383);
    sceSdSetParam(SD_P_MVOLR | 1, 16383);
}

void pdiSpuInit(void) {
    if (++s_initCount == 1) {
        initHardware();
        pdiSpuInitDmaChannels();
        pdiSpuInitIrqSystem();
        pdiSpuInitKeyState();
        pdiSpuInitVoiceStatus();
        pdiSpuInitDmaQueue();
        pdiSpuInitRpc();
        pdiCreateAndStartThreadSimple(pdiSpuKeyThread, 9, NULL);
        pdiCreateAndStartThreadSimple(pdiSpuDmaThread, 22, NULL);
        pdiCreateAndStartThreadSimple(pdiSpuRpcThread, 21, (void *)0);
        pdiCreateAndStartThreadSimple(pdiSpuRpcThread, 77, (void *)1);
    }
}

void pdiSpuTerm(void) {
    --s_initCount;
}
