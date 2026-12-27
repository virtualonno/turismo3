#include "ee_hw.h"
#include "core/system/audio_rpc.h"
#include "core/rtti/type_info_storage.h"
#include "gt3/edition_manifest.h"
#include "core/system/rtti_runtime.h"

long long spuStatusBuffer[8] __attribute__((aligned(64), section(".data"))) = {0};

// RPC sat in the unnamed namespace of pdispu2.cxx, whose generated name
// ends in characters drawn at random on each compile. Its type information is
// spelled out under the class's linkage name so the vtable resolves to it.
namespace pdispu2 { class RPC; }
typedef TypeInfoStorage<pdispu2::RPC> RpcTypeInfo;

extern "C" {
static const char rpcTypeName[] = GT3_AUDIO_RPC_TYPE_NAME;
extern int __ti12PDIClientRpc[2];

inline void *__tfQ27pdispu23RPC() {
    if (!RpcTypeInfo::words[0]) {
        __tf12PDIClientRpc();
        __rtti_si(RpcTypeInfo::words, rpcTypeName, __ti12PDIClientRpc);
    }
    return RpcTypeInfo::words;
}
}

namespace pdispu2 {

class RPC : public PDIClientRpc {
public:
    union {
        SpuState state;
        struct {
            unsigned int spuAddr;
            unsigned int eeAddr;
            unsigned int size;
        } dma;
        struct {
            int command;
            int firstParam;
            int secondParam;
        } cmd;
        char raw[848];
    } m_buf __attribute__((aligned(16)));

    RPC();
    virtual ~RPC();

    void transfer(int cmd, void *eeAddr, unsigned int spuAddr, unsigned int size);

    int initRpc() {
        char raw[128];
        int *buf = (int *)(((int)raw + 63) & -64);
        WaitSema(m_sema);
        call(0, 0, buf, 64);
        return buf[0];
    }

    void queryStatus() {
        WaitSema(m_sema);
        call(3, 0, spuStatusBuffer, 64);
    }

    void commitState(SpuState *state) {
        WaitSema(m_sema);
        int ie = disableInterrupts();
        m_buf.state = *state;
        state->dirty = 0;
        if (ie != 0) {
            ee_ei();
        }
        call(4, 1, spuStatusBuffer, 64);
    }

    void sendCmd(int command, int firstParam, int secondParam) {
        WaitSema(m_sema);
        m_buf.cmd.command = command;
        m_buf.cmd.firstParam = firstParam;
        m_buf.cmd.secondParam = secondParam;
        call(5, 1, 0, 0);
    }
};

static RPC s_spuRpc;
static RPC s_spuDmaRpc;

RPC::RPC() {
    m_sendBuf = m_buf.raw;
    m_sendSize = sizeof(m_buf);
}

RPC::~RPC() {}

void RPC::transfer(int cmd, void *eeAddr, unsigned int spuAddr, unsigned int size) {
    WaitSema(m_sema);
    m_buf.dma.spuAddr = spuAddr;
    m_buf.dma.eeAddr = (unsigned int)eeAddr;
    m_buf.dma.size = size;
    SyncDCache(eeAddr, (char *)eeAddr + size);
    call(cmd, 0, 0, 0);
    SyncDCache(eeAddr, (char *)eeAddr + size);
}

void init() {
    s_spuRpc.bind(0x53505550U);
    s_spuDmaRpc.bind(0x53505556U);
}

void sendToSpu(void *eeAddr, unsigned int spuAddr, unsigned int size) {
    s_spuDmaRpc.transfer(1, eeAddr, spuAddr, size);
}

void recvFromSpu(void *eeAddr, unsigned int spuAddr, unsigned int size) {
    s_spuDmaRpc.transfer(2, eeAddr, spuAddr, size);
}

void queryStatus() {
    s_spuRpc.queryStatus();
}

void commitState(SpuState *state) {
    s_spuRpc.commitState(state);
}

void sendCmd(int command, int firstParam, int secondParam) {
    s_spuRpc.sendCmd(command, firstParam, secondParam);
}

void resetState(SpuState *state) {
    memset(state, 0, sizeof(SpuState));
    int i;
    SpuVoiceState *v = state->voices;
    for (i = 0; i < 48; ++i, ++v) {
        v->flags = 80;
    }
    SpuCoreState *core = state->cores;
    for (i = 0; i < 2; ++i, ++core) {
        core->reverb.core = i;
        core->addr = (i != 0) ? 4044 : 4032;
        core->volL = 16383;
        core->volR = 16383;
        core->effVolL = 32767;
        core->effVolR = 32767;
        core->reverbOn = 0;
        core->reverb.w1 = 0;
    }
    state->masterVolL = 16383;
    state->masterVolR = 16383;
}

void setReverbEnable(SpuState *state, int core0Flag, int core1Flag) {
    int ie = disableInterrupts();
    state->cores[0].reverbOn = (unsigned char)core0Flag;
    state->cores[1].reverbOn = (unsigned char)core1Flag;
    if (ie != 0) {
        ee_ei();
    }
}

void setReverbParam(SpuState *state, const SpuReverbParam *src0, const SpuReverbParam *src1) {
    int ie = disableInterrupts();
    state->dirty = 1;
    state->cores[0].reverb = *src0;
    state->cores[0].reverb.core = 0;
    state->cores[1].reverb = *src1;
    state->cores[1].reverb.core = 1;
    if (ie != 0) {
        ee_ei();
    }
}

void setEffectVolume(SpuState *state, int volL, int volR) {
    int ie = disableInterrupts();
    state->cores[0].effVolL = (short)volL;
    state->cores[0].effVolR = (short)volR;
    state->cores[1].effVolL = (short)volL;
    state->cores[1].effVolR = (short)volR;
    if (ie != 0) {
        ee_ei();
    }
}

long long getStatus() {
    SyncDCache(spuStatusBuffer, (char *)spuStatusBuffer + 64);
    return spuStatusBuffer[0];
}

} /* namespace pdispu2 */
