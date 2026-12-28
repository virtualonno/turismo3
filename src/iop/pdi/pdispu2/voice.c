#include "pdi/pdispu2/pdispu2_internal.h"

typedef struct CoreSwitchState {
    u_int koff;
    u_int kon;
    u_int pmon;
    u_int non;
    u_int vmixl;
    u_int vmixel;
    u_int vmixr;
    u_int vmixer;
    int active;
    u_int keyOnPending;
    u_int endxMask;
} CoreSwitchState;

typedef struct VoiceStatusState {
    CoreSwitchState cores[2];
    long long status;
} VoiceStatusState;

static VoiceStatusState s_voiceStatus;

static void setEffectEnable(int core, int enable) {
    int oldstat;

    CpuSuspendIntr(&oldstat);
    sceSdSetCoreAttr(core | SD_C_EFFECT_ENABLE, enable);
    CpuResumeIntr(oldstat);
}

void pdiSpuInitVoiceStatus(void) {
    memset(&s_voiceStatus, 0, sizeof(s_voiceStatus));
}

void *pdiSpuQueryVoiceStatus(void) {
    VoiceStatusState *st = &s_voiceStatus;
    int c;

    for (c = 0; c < 2; c++) {
        CoreSwitchState *cs = &st->cores[c];
        int core = c;
        u_int finished = sceSdGetSwitch(c | SD_S_ENDX);
        int active = cs->active;
        u_int pending = cs->keyOnPending;
        u_int bit = 1;
        int v;

        finished &= cs->endxMask;

        for (v = 0; v < 24; v++, bit <<= 1) {
            if (pending & bit) {
                if (sceSdGetParam(core | (v << 1) | SD_VP_ENVX) == 0) {
                    finished |= bit;
                }
            }
        }
        active &= ~finished;
        pending &= ~finished;
        cs->active = active;
        cs->keyOnPending = pending;
    }
    st->status =
        ((long long)st->cores[1].active << 24) |
        (long long)st->cores[0].active;
    return &st->status;
}

void *pdiSpuApplySpuState(SpuState *state) {
    int c;
    int v;
    int oldstat;
    SpuVoiceState *vs;

    {
        CoreSwitchState *cores = s_voiceStatus.cores;
        vs = state->voices;
        for (c = 0; c < 2; c++) {
            CoreSwitchState *cs = &cores[c];
            u_int koff = 0;
            u_int kon = 0;
            u_int pmon = 0;
            u_int non = 0;
            u_int vmixl = 0;
            u_int vmixel = 0;
            u_int vmixr = 0;
            u_int vmixer = 0;
            u_int endxMask = 0;
            u_int bit = 1;
            int active = cs->active;
            u_int pending = cs->keyOnPending;

            for (v = 0; v < 24; v++, vs++, bit <<= 1) {
                short flags = vs->flags;
                int shifted = flags << v;

                koff |= bit & shifted;
                kon |= bit & (shifted >> 1);
                pmon |= bit & (shifted >> 2);
                non |= bit & (shifted >> 3);
                vmixl |= bit & (shifted >> 4);
                vmixel |= bit & (shifted >> 5);
                vmixr |= bit & (shifted >> 6);
                vmixer |= bit & (shifted >> 7);
                endxMask |= bit & ((flags >> 8) << v);
            }
            active |= kon;
            pending |= koff;
            pending &= ~kon;
            cs->koff = koff;
            cs->kon = kon;
            cs->pmon = pmon;
            cs->non = non;
            cs->vmixl = vmixl;
            cs->vmixel = vmixel;
            cs->vmixr = vmixr;
            cs->vmixer = vmixer;
            cs->active = active;
            cs->keyOnPending = pending;
            cs->endxMask = endxMask;
        }
    }

    vs = state->voices;
    for (c = 0; c < 2; c++) {
        int core = c;
        for (v = 0; v < 24; v++, vs++) {
            int flags = vs->flags;
            int vc = core | (v << 1);
            if (flags & 0x0002) {
                vs->flags = flags & ~0x0400;
                sceSdSetParam(vc | SD_VP_VOLL, 0);
                sceSdSetParam(vc | SD_VP_VOLR, 0);
            }
        }
    }

    pdiSpuKeyOff(s_voiceStatus.cores[0].koff, s_voiceStatus.cores[1].koff);
    pdiSpuKeyDelay();

    if (state->dirty != 0) {
        CpuSuspendIntr(&oldstat);
        for (c = 0; c < 2; c++) {
            state->cores[c].reverb.core = c;
            sceSdSetEffectAttr(c, &state->cores[c].reverb);
        }
        CpuResumeIntr(oldstat);
    }

    for (c = 0; c < 2; c++) {
        SpuCoreState *core = &state->cores[c];
        short *ev;
        setEffectEnable(c, core->reverbOn);
        sceSdSetParam(c | SD_P_MMIX, core->addr);
        ev = &core->effVolL;
        sceSdSetParam(c | SD_P_EVOLL, ev[0]);
        sceSdSetParam(c | SD_P_EVOLR, ev[1]);
    }

    {
        CoreSwitchState *cores = s_voiceStatus.cores;
        vs = state->voices;
        for (c = 0; c < 2; c++) {
            CoreSwitchState *cs = &cores[c];
            int core = c;
            for (v = 0; v < 24; v++, vs++) {
                int flags = vs->flags;
                int vc = core | (v << 1);
                if (flags & 0x0200) {
                    sceSdSetParam(vc | SD_VP_PITCH, vs->pitch);
                }
                if (flags & 0x0400) {
                    sceSdSetParam(vc | SD_VP_VOLL, vs->left);
                    sceSdSetParam(vc | SD_VP_VOLR, vs->right);
                }
                if (flags & 0x0800) {
                    sceSdSetAddr(vc | SD_VA_SSA, vs->address);
                    sceSdSetParam(vc | SD_VP_ADSR1, vs->attack);
                    sceSdSetParam(vc | SD_VP_ADSR2, vs->release);
                }
            }
            sceSdSetSwitch(core | SD_S_PMON, cs->pmon);
            sceSdSetSwitch(core | SD_S_NON, cs->non);
            sceSdSetSwitch(core | SD_S_VMIXL, cs->vmixl);
            sceSdSetSwitch(core | SD_S_VMIXEL, cs->vmixel);
            sceSdSetSwitch(core | SD_S_VMIXR, cs->vmixr);
            sceSdSetSwitch(core | SD_S_VMIXER, cs->vmixer);
        }
    }

    pdiSpuKeyOn(s_voiceStatus.cores[0].kon, s_voiceStatus.cores[1].kon);

    vs = state->voices;
    for (c = 0; c < 2; c++) {
        int core = c;
        for (v = 0; v < 24; v++, vs++) {
            int flags = vs->flags;
            int vc = core | (v << 1);
            if (flags & 0x0002) {
                sceSdSetParam(vc | SD_VP_VOLL, vs->left);
                sceSdSetParam(vc | SD_VP_VOLR, vs->right);
            }
        }
    }

    pdiSpuKeyDelay();
    return pdiSpuQueryVoiceStatus();
}
