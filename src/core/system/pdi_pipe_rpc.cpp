#include "core/system/pdi_client_rpc.h"
#include "core/rtti/type_info_storage.h"
#include "gt3/edition_manifest.h"
#include "core/system/rtti_runtime.h"

extern "C" char *strcpy(char *dst, const char *src);

// RPC sat in the unnamed namespace of pdipipe.cxx, whose generated name
// ends in characters drawn at random on each compile. Its type information is
// spelled out under the class's linkage name so the vtable resolves to it.
namespace pdipipe { class RPC; }
typedef TypeInfoStorage<pdipipe::RPC> RpcTypeInfo;

extern "C" {
static const char rpcTypeName[] = GT3_PIPE_RPC_TYPE_NAME;
extern int __ti12PDIClientRpc[2];

inline void *__tfQ27pdipipe3RPC() {
    if (!RpcTypeInfo::words[0]) {
        __tf12PDIClientRpc();
        __rtti_si(RpcTypeInfo::words, rpcTypeName, __ti12PDIClientRpc);
    }
    return RpcTypeInfo::words;
}
}

namespace pdipipe {

class RPC : public PDIClientRpc {
public:
    union {
        struct {
            int w0;
            int w1;
            int w2;
            int pad3;
            int pad4;
            char path[108];
        } open;
        struct {
            int handle;
            void *buf;
            int size;
        } rw;
        char path[128];
        int handle;
        char raw[128];
    } m_buf __attribute__((aligned(16)));

    RPC();
    virtual ~RPC();

    int openCmd(int cmd, int a, int b, int c, const char *path);
    void transferCmd(int cmd, int handle, void *buf, int size);

    int initRpc() {
        int replySize = 64;
        char raw[replySize + 64];
        int *buf = (int *)(((int)raw + 63) & -64);
        WaitSema(m_sema);
        call(0, 0, buf, replySize);
        return buf[0];
    }

    void transferNoSync(int cmd, int handle, void *buf, int size) {
        WaitSema(m_sema);
        m_buf.rw.handle = handle;
        m_buf.rw.buf = buf;
        m_buf.rw.size = size;
        call(cmd, 0, 0, 0);
    }

    void close(int handle) {
        WaitSema(m_sema);
        m_buf.handle = handle;
        call(1, 0, 0, 0);
    }

    int statCmd(int cmd, const char *path, int *out0, int *out1) {
        int replySize = 64;
        char raw[replySize + 64];
        int *buf = (int *)(((int)raw + 63) & -64);
        WaitSema(m_sema);
        strcpy(m_buf.path, path);
        call(cmd, 0, buf, replySize);
        *out0 = buf[0];
        *out1 = buf[1];
        if (*out0 == -1) {
            return -1;
        }
        return 0;
    }
};

static RPC s_pipeRpc;

RPC::RPC() {
    m_sendBuf = m_buf.raw;
    m_sendSize = sizeof(m_buf);
}

RPC::~RPC() {}

int RPC::openCmd(int cmd, int a, int b, int c, const char *path) {
    int replySize = 64;
    char raw[replySize + 64];
    int *buf = (int *)(((int)raw + 63) & -64);
    WaitSema(m_sema);
    m_buf.open.w0 = a;
    m_buf.open.w1 = b;
    m_buf.open.w2 = c;
    m_buf.open.path[0] = 0;
    if (path != 0) {
        strcpy(m_buf.open.path, path);
    }
    call(cmd, 0, buf, replySize);
    return buf[0];
}

void RPC::transferCmd(int cmd, int handle, void *buf, int size) {
    WaitSema(m_sema);
    m_buf.rw.handle = handle;
    m_buf.rw.buf = buf;
    m_buf.rw.size = size;
    SyncDCache(buf, (char *)buf + size);
    call(cmd, 0, 0, 0);
    SyncDCache(buf, (char *)buf + size);
}

void init() {
    s_pipeRpc.bind(0x50444950U);
}

int openRead(int a, int b, int c, const char *path) {
    return s_pipeRpc.openCmd(2, a, b, c, path);
}

int openWrite(int a, int b, int c, const char *path) {
    return s_pipeRpc.openCmd(5, a, b, c, path);
}

void read(int handle, void *buf, int size) {
    s_pipeRpc.transferCmd(3, handle, buf, size);
}

void readEx(int handle, void *buf, int size, int noCache) {
    if (noCache == 0) {
        s_pipeRpc.transferCmd(3, handle, buf, size);
    } else {
        s_pipeRpc.transferNoSync(4, handle, buf, size);
    }
}

void write(int handle, void *buf, int size) {
    s_pipeRpc.transferCmd(6, handle, buf, size);
}

void close(int handle) {
    s_pipeRpc.close(handle);
}

int stat(const char *path, int *out0, int *out1, int flag) {
    return s_pipeRpc.statCmd((flag == 0) ? 7 : 8, path, out0, out1);
}

} /* namespace pdipipe */
