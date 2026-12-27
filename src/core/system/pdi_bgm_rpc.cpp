#include "ee_hw.h"
#include "core/system/audio_rpc.h"
#include "core/rtti/type_info_storage.h"
#include "gt3/edition_manifest.h"
#include "core/system/rtti_runtime.h"

BgmStatus bgmStatus __attribute__((aligned(16), section(".data"))) = {0};

// RPC sat in the unnamed namespace of pdibgm.cxx, whose generated name
// ends in characters drawn at random on each compile. Its type information is
// spelled out under the class's linkage name so the vtable resolves to it.
namespace pdibgm { class RPC; }
typedef TypeInfoStorage<pdibgm::RPC> RpcTypeInfo;

extern "C" {
static const char rpcTypeName[] = GT3_BGM_RPC_TYPE_NAME;
extern int __ti12PDIClientRpc[2];

inline void *__tfQ26pdibgm3RPC() {
    if (!RpcTypeInfo::words[0]) {
        __tf12PDIClientRpc();
        __rtti_si(RpcTypeInfo::words, rpcTypeName, __ti12PDIClientRpc);
    }
    return RpcTypeInfo::words;
}
}

namespace pdibgm {

class RPC : public PDIClientRpc {
public:
    union {
        struct {
            int p0;
            int p1;
            int p2;
            int p3;
            char path[112];
        } play;
        int volInt;
        char raw[128];
    } m_buf __attribute__((aligned(16)));

    RPC();
    virtual ~RPC();

    void pause() {
        send(4, 1);
    }

    void resume() {
        send(5, 1);
    }

    void stop() {
        send(2, 1);
    }

    void play(int param0, int param1, int param2, int param3, const char *path) {
        WaitSema(m_sema);
        bgmStatus.pos = -1LL;
        bgmStatus.w14 = 0;
        m_buf.play.p0 = param0;
        m_buf.play.p1 = param1;
        m_buf.play.p2 = param2;
        m_buf.play.p3 = param3;
        m_buf.play.path[0] = 0;
        if (path != 0) {
            strcpy(m_buf.play.path, path);
        }
        call(1, 1, 0, 0);
    }

    void setVolumeInt(int volInt) {
        WaitSema(m_sema);
        m_buf.volInt = volInt;
        call(3, 1, 0, 0);
    }

    void pollStatus() {
        void *raw = __builtin_alloca(128);
        BgmStatus *buf = (BgmStatus *)(((int)raw + 63) & -64);
        WaitSema(m_sema);
        call(6, 0, buf, 64);
        int ie = disableInterrupts();
        bgmStatus = *buf;
        if (ie != 0) {
            ee_ei();
        }
    }
};

static RPC s_bgmRpc;

RPC::RPC() {
    m_sendBuf = m_buf.raw;
    m_sendSize = sizeof(m_buf);
}

RPC::~RPC() {}

void init() {
    s_bgmRpc.bind(0x5042474dU);
}

void play(int param0, int param1, int param2, int param3, const char *path) {
    s_bgmRpc.play(param0, param1, param2, param3, path);
}

void pause() {
    s_bgmRpc.pause();
}

void resume() {
    s_bgmRpc.resume();
}

void stop() {
    s_bgmRpc.stop();
}

static inline float clampMax(float a, float b) {
    return ee_max_s(a, b);
}

static inline float clampMin(float a, float b) {
    return ee_min_s(a, b);
}

void setVolume(float vol) {
    float lo = -1.0f;
    float hi = 1.0f;
    vol = clampMin(clampMax(vol, lo), hi);
    int v = (int)(vol * 32768.0f);
    s_bgmRpc.setVolumeInt(v);
}

void pollStatus() {
    s_bgmRpc.pollStatus();
}

float getStatus(int *out0, int *out1, int *out2) {
    int ie = disableInterrupts();
    if (out0 != 0) {
        *out0 = bgmStatus.w08;
    }
    if (out1 != 0) {
        *out1 = bgmStatus.w10;
    }
    if (out2 != 0) {
        *out2 = bgmStatus.w14;
    }
    float sec = (float)bgmStatus.pos / 1000000.0f;
    if (ie != 0) {
        ee_ei();
    }
    return sec;
}

} /* namespace pdibgm */
