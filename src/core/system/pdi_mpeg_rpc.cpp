#include "core/system/pdi_client_rpc.h"
#include "core/rtti/type_info_storage.h"
#include "gt3/edition.h"
#include "gt3/edition_manifest.h"
#include "core/system/rtti_runtime.h"

extern "C" char *strcpy(char *dst, const char *src);

// RPC sat in the unnamed namespace of pdimpeg.cxx, whose generated name
// ends in characters drawn at random on each compile. Its type information is
// spelled out under the class's linkage name so the vtable resolves to it.
namespace pdimpeg { class RPC; }
typedef TypeInfoStorage<pdimpeg::RPC> RpcTypeInfo;

extern "C" {
static const char rpcTypeName[] = GT3_MPEG_RPC_TYPE_NAME;
extern int __ti12PDIClientRpc[2];

inline void *__tfQ27pdimpeg3RPC() {
    if (!RpcTypeInfo::words[0]) {
        __tf12PDIClientRpc();
        __rtti_si(RpcTypeInfo::words, rpcTypeName, __ti12PDIClientRpc);
    }
    return RpcTypeInfo::words;
}
}

namespace pdimpeg {

class RPC : public PDIClientRpc {
public:
#if GT3_DUAL_MPEG_RPC
    union {
        struct {
            int p0;
            int p1;
            int p2;
            char path[116];
        } open;
        struct {
            void *buf;
            int size;
        } read;
        struct {
            long long a;
            long long b;
        } audio;
        char raw[128];
    } m_buf __attribute__((aligned(16)));
#else
    struct {
        struct {
            int p0;
            int p1;
            int p2;
            char path[116];
        } open;
        struct {
            void *buf;
            int size;
        } read;
        long long audio;
    } m_buf __attribute__((aligned(16)));
#endif

    RPC();
    virtual ~RPC();

    void close() {
        send(4, 0);
    }

    void open(int p0, int p1, int p2, const char *path) {
        WaitSema(m_sema);
        m_buf.open.p0 = p0;
        m_buf.open.p1 = p1;
        m_buf.open.p2 = p2;
        m_buf.open.path[0] = 0;
        if (path != 0) {
            strcpy(m_buf.open.path, path);
        }
        call(1, 0, 0, 0);
    }

    void read(void *buf, int size) {
        WaitSema(m_sema);
        m_buf.read.buf = buf;
        m_buf.read.size = size;
        SyncDCache(buf, (char *)buf + size);
        call(2, 0, 0, 0);
    }

#if !GT3_DUAL_MPEG_RPC
    void sendAudio(long long a) {
        WaitSema(m_sema);
        m_buf.audio = a;
        call(3, 0, 0, 0);
    }
#else
    void sendAudio(long long a, long long b) {
        WaitSema(m_sema);
        m_buf.audio.a = a;
        m_buf.audio.b = b;
        call(3, 1, 0, 0);
    }
#endif
};

#if GT3_DUAL_MPEG_RPC
static RPC s_mpegRpc[2];
#else
static RPC s_mpegRpc;
#endif

RPC::RPC() {
    m_sendBuf = &m_buf;
    m_sendSize = sizeof(m_buf);
}

RPC::~RPC() {}

void init() {
#if GT3_DUAL_MPEG_RPC
    s_mpegRpc[0].bind(0x4d504731U);
    s_mpegRpc[1].bind(0x4d504732U);
#else
    s_mpegRpc.bind(0x4d504547U);
#endif
}

void open(int p0, int p1, int p2, const char *path) {
#if GT3_DUAL_MPEG_RPC
    s_mpegRpc[0].open(p0, p1, p2, path);
#else
    s_mpegRpc.open(p0, p1, p2, path);
#endif
}

void read(void *buf, int size) {
#if GT3_DUAL_MPEG_RPC
    s_mpegRpc[0].read(buf, size);
#else
    s_mpegRpc.read(buf, size);
#endif
}

#if !GT3_DUAL_MPEG_RPC
void sendAudio(long long a) {
    s_mpegRpc.sendAudio(a);
}
#else
void sendAudio(long long a, long long b) {
    s_mpegRpc[1].sendAudio(a, b);
}
#endif

void close() {
#if GT3_DUAL_MPEG_RPC
    s_mpegRpc[0].close();
#else
    s_mpegRpc.close();
#endif
}

} /* namespace pdimpeg */
