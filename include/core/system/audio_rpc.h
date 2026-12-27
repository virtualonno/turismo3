#ifndef CORE_SYSTEM_AUDIO_RPC_H
#define CORE_SYSTEM_AUDIO_RPC_H

#include "core/system/pdi_client_rpc.h"

extern "C" {
int disableInterrupts(void);
void *memset(void *s, int c, unsigned int n);
char *strcpy(char *dst, const char *src);
}

struct SpuVoiceState {
    short flags;
    unsigned short pitch;
    short left, right;
    unsigned address;
    unsigned short attack, release;
};

struct SpuReverbParam {
    int core;
    int w1; // Effect mode and flags
    short depthLeft, depthRight;
    int delay;
    int feedback;
};

struct SpuCoreState {
    short volL;
    short volR;
    short effVolL;
    short effVolR;
    unsigned char reverbOn;
    unsigned char pad[3];
    int addr;
    SpuReverbParam reverb;
};

struct SpuState {
    SpuVoiceState voices[48];
    SpuCoreState cores[2];
    short masterVolL;
    short masterVolR;
    int dirty;
};

struct BgmStatus {
    long long pos;
    int w08;
    int w0c;
    int w10;
    int w14;
    int rest[10];
};

namespace pdispu2 {
    void init();
    void sendToSpu(void *eeAddr, unsigned int spuAddr, unsigned int size);
    void recvFromSpu(void *eeAddr, unsigned int spuAddr, unsigned int size);
    void queryStatus();
    void commitState(SpuState *state);
    void sendCmd(int arg0, int arg1, int arg2);
    void resetState(SpuState *state);
    void setReverbEnable(SpuState *state, int core0Flag, int core1Flag);
    void setReverbParam(SpuState *state, const SpuReverbParam *src0, const SpuReverbParam *src1);
    void setEffectVolume(SpuState *state, int volL, int volR);
    long long getStatus();
}

namespace pdibgm {
    void init();
    void play(int param0, int param1, int param2, int param3, const char *path);
    void pause();
    void resume();
    void stop();
    void setVolume(float vol);
    void pollStatus();
    float getStatus(int *out0, int *out1, int *out2);
}

#endif /* CORE_SYSTEM_AUDIO_RPC_H */
