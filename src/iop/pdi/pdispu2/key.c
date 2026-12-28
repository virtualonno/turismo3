#include "pdi/pdispu2/pdispu2_internal.h"

typedef struct PdiSpuKeyState {
    int sema;
    u_int keyOn[2];
    u_int keyOff[2];
} PdiSpuKeyState;

static PdiSpuKeyState s_keyState;

void pdiSpuInitKeyState(void) {
    s_keyState.sema = pdiCreateSema(0);
}

void pdiSpuKeyOnCore(int core, u_int mask) {
    int oldstat;

    if (mask != 0) {
        PdiSpuKeyState *ks = &s_keyState;
        CpuSuspendIntr(&oldstat);
        ks->keyOn[core] |= mask;
        CpuResumeIntr(oldstat);
        pdiSignalSema(ks->sema);
    }
}

void pdiSpuKeyOffCore(int core, u_int mask) {
    int oldstat;

    if (mask != 0) {
        PdiSpuKeyState *ks = &s_keyState;
        CpuSuspendIntr(&oldstat);
        ks->keyOff[core] |= mask;
        CpuResumeIntr(oldstat);
        pdiSignalSema(ks->sema);
    }
}

void pdiSpuKeyOn(u_int mask0, u_int mask1) {
    int oldstat;

    if ((mask0 | mask1) != 0) {
        PdiSpuKeyState *ks = &s_keyState;
        CpuSuspendIntr(&oldstat);
        ks->keyOn[0] |= mask0;
        ks->keyOn[1] |= mask1;
        CpuResumeIntr(oldstat);
        pdiSignalSema(ks->sema);
    }
}

void pdiSpuKeyOff(u_int mask0, u_int mask1) {
    int oldstat;

    if ((mask0 | mask1) != 0) {
        PdiSpuKeyState *ks = &s_keyState;
        CpuSuspendIntr(&oldstat);
        ks->keyOff[0] |= mask0;
        ks->keyOff[1] |= mask1;
        CpuResumeIntr(oldstat);
        pdiSignalSema(ks->sema);
    }
}

void pdiSpuKeyDelay(void) {
    DelayThread(100);
}

void pdiSpuKeyThread(void *arg) {
    int oldstat;
    u_int koff0, koff1, kon0, kon1;

    (void)arg;
    for (;;) {
        pdiWaitSema(s_keyState.sema);
        CpuSuspendIntr(&oldstat);
        koff0 = s_keyState.keyOff[0];
        koff1 = s_keyState.keyOff[1];
        kon0 = s_keyState.keyOn[0];
        kon1 = s_keyState.keyOn[1];
        s_keyState.keyOn[0] = 0;
        s_keyState.keyOn[1] = 0;
        s_keyState.keyOff[0] = 0;
        s_keyState.keyOff[1] = 0;
        koff0 &= ~kon0;
        koff1 &= ~kon1;
        if (koff0 != 0) {
            sceSdSetSwitch(SD_S_KOFF | 0, koff0);
        }
        if (koff1 != 0) {
            sceSdSetSwitch(SD_S_KOFF | 1, koff1);
        }
        if (kon0 != 0) {
            sceSdSetSwitch(SD_S_KON | 0, kon0);
        }
        if (kon1 != 0) {
            sceSdSetSwitch(SD_S_KON | 1, kon1);
        }
        CpuResumeIntr(oldstat);
        pdiSpuKeyDelay();
    }
}
