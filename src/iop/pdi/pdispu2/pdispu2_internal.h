#ifndef IOP_PDISPU2_INTERNAL_H
#define IOP_PDISPU2_INTERNAL_H

#include "iop/pdispu2.h"

/* EE<->IOP shared SPU2 voice & core state (matches audio_rpc.h, 848 bytes) */
typedef struct SpuVoiceState {
    short flags;
    u_short pitch;
    short left;
    short right;
    u_int address;
    u_short attack;
    u_short release;
} SpuVoiceState;

typedef struct SpuCoreState {
    short volL;
    short volR;
    short effVolL;
    short effVolR;
    u_char reverbOn;
    u_char pad[3];
    int addr;
    sceSdEffectAttr reverb;
} SpuCoreState;

typedef struct SpuState {
    SpuVoiceState voices[48];
    SpuCoreState cores[2];
    short masterVolL;
    short masterVolR;
    int dirty;
} SpuState;

/* resource.c */
extern void pdiSpuInitDmaChannels(void);
extern void pdiSpuSetTransIntrHandler(int ch, sceSdTransIntrHandler fn, void *arg);
extern void pdiSpuInitIrqSystem(void);

/* key.c */
extern void pdiSpuInitKeyState(void);
extern void pdiSpuKeyThread(void *arg);

/* voice.c */
extern void pdiSpuInitVoiceStatus(void);
extern void *pdiSpuQueryVoiceStatus(void);
extern void *pdiSpuApplySpuState(SpuState *state);

/* rpc.c */
extern void pdiSpuInitRpc(void);
extern void pdiSpuRpcThread(void *arg);

/* spu.c */
extern void pdiSpuSetSpdifOut(int enable);
extern void pdiSpuSetSpdifCopyProtect(int prohibit);
extern void pdiSpuSetSpdifMedia(int dvd);
extern void pdiSpuSetSpdifBypass(int bypass);
extern void pdiSpuApplySpdifMode(void);
extern void pdiSpuInit(void);
extern void pdiSpuTerm(void);

/* dma.c */
extern void pdiSpuInitDmaQueue(void);
extern void pdiSpuDmaThread(void *arg);

/* main.c */
extern int pdiSpuModuleInit(void);

#endif /* IOP_PDISPU2_INTERNAL_H */
