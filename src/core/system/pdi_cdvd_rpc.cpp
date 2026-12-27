#include "core/system/pdi_client_rpc.h"

#include "core/rtti/type_info_storage.h"
#include "core/system/pdi_cdvd_rpc.h"
#include "gt3/edition.h"
#include "gt3/edition_manifest.h"
#include "core/system/rtti_runtime.h"
#if !GT3_SDK_224
#include <libcdvd.h>
#include <libscf.h>
#endif

#if GT3_SDK_224
struct sceCdCLOCK;
namespace pdistd {
void convertGmt(sceCdCLOCK *clock);
void convertLocal(sceCdCLOCK *clock);
}
#endif

// RPC and RPC2 sat in the unnamed namespace of pdicdvd.cxx, whose generated name
// ends in characters drawn at random on each compile. Their type information is
// spelled out under the classes' linkage names so the vtables resolve to it.
namespace pdicdvd { class RPC; class RPC2; }
typedef TypeInfoStorage<pdicdvd::RPC> RpcTypeInfo;
typedef TypeInfoStorage<pdicdvd::RPC2> Rpc2TypeInfo;

extern "C" {
static const char rpc2TypeName[] = GT3_CDVD_RPC2_TYPE_NAME;
static const char rpcTypeName[] = GT3_CDVD_RPC_TYPE_NAME;
extern int __ti12PDIClientRpc[2];

inline void *__tfQ27pdicdvd3RPC() {
    if (!RpcTypeInfo::words[0]) {
        __tf12PDIClientRpc();
        __rtti_si(RpcTypeInfo::words, rpcTypeName, __ti12PDIClientRpc);
    }
    return RpcTypeInfo::words;
}
}

namespace pdicdvd {

static int s_cdvdMutex = -1;

class RPC : public PDIClientRpc {
public:
    int m_reading;
    int m_readDoneSema;
    union {
        struct {
            unsigned int lsn;
            int sectors;
            void *buf;
            int mode;
        } read;
        CdClock clock;
        char raw[16];
    } m_send __attribute__((aligned(16)));
    int m_recv[16] __attribute__((aligned(64)));

    RPC();
    virtual ~RPC();
    virtual void onEnd();

    void stop() {
        send(1, 1);
    }

    int initRpc() {
        char raw[128];
        int *buf = (int *)(((int)raw + 63) & -64);
        WaitSema(m_sema);
        call(0, 0, buf, 64);
        return buf[0];
    }

    void setClock(const CdClock *clk) {
        WaitSema(m_sema);
        m_send.clock = *clk;
        call(2, 1, 0, 0);
    }

    void readAsync(void *buf, unsigned int lsn, int sectors, int mode) {
        WaitSema(s_cdvdMutex);
        WaitSema(m_sema);
        m_reading = 1;
        m_send.read.lsn = lsn;
        m_send.read.sectors = sectors;
        m_send.read.buf = buf;
        m_send.read.mode = mode;
        SyncDCache(buf, (char *)buf + sectors);
        call(3, 1, m_recv, 64);
        pdistdSignalSema(s_cdvdMutex);
    }

    int waitRead() {
        WaitSema(m_readDoneSema);
        return m_recv[0] == 0;
    }

    int isReading() {
        WaitSema(s_cdvdMutex);
        int busy = m_reading;
        pdistdSignalSema(s_cdvdMutex);
        return busy;
    }
};

} /* namespace pdicdvd */

// Emitted among the inline members, in the order the classes are written.
extern "C" {
inline void *__tfQ27pdicdvd4RPC2() {
    if (!Rpc2TypeInfo::words[0]) {
        __tf12PDIClientRpc();
        __rtti_si(Rpc2TypeInfo::words, rpc2TypeName, __ti12PDIClientRpc);
    }
    return Rpc2TypeInfo::words;
}
}

namespace pdicdvd {

class RPC2 : public PDIClientRpc {
public:
    int m_send[1] __attribute__((aligned(64)));

    RPC2();
    virtual ~RPC2();

    void stop() {
        send(1, 1);
    }

    unsigned long long readClockRaw() {
        void *raw = __builtin_alloca(128);
        unsigned int *buf = (unsigned int *)(((int)raw + 63) & -64);
        WaitSema(m_sema);
        call(2, 0, buf, 64);
        return ((unsigned long long)buf[1] << 32) | buf[0];
    }
};

static RPC s_cdvdRpc;
static RPC2 s_cdvdRpc2;

RPC::RPC() {
    m_reading = 0;
    m_sendBuf = &m_send;
    m_sendSize = sizeof(m_send);
    m_readDoneSema = pdistdCreateSema(0);
}

RPC::~RPC() {}

void RPC::onEnd() {
    if (m_reading != 0) {
        m_reading = 0;
        pdistdSignalSema(m_readDoneSema);
    }
}

RPC2::RPC2() {
    m_sendBuf = m_send;
    m_sendSize = sizeof(m_send);
}

RPC2::~RPC2() {}

void init() {
    s_cdvdMutex = pdistdCreateSema(1);
    s_cdvdRpc.bind(0x50434456U);
    s_cdvdRpc2.bind(0x50636476U);
}

void stop() {
    s_cdvdRpc.stop();
}

void setClock(const CdClock *clk) {
    s_cdvdRpc.setClock(clk);
}

int readSync(void *buf, unsigned int lsn, int sectors, int mode) {
    void readAsync(void *, unsigned int, int, int);
    int waitRead();
    readAsync(buf, lsn, sectors, mode);
    return waitRead();
}

void readAsync(void *buf, unsigned int lsn, int sectors, int mode) {
    s_cdvdRpc.readAsync(buf, lsn, sectors, mode);
}

int waitRead() {
    return s_cdvdRpc.waitRead();
}

int isReading() {
    return s_cdvdRpc.isReading();
}

void stop2() {
    s_cdvdRpc2.stop();
}

unsigned long long readClockRaw() {
    return s_cdvdRpc2.readClockRaw();
}

static unsigned short s_yearDays[4] = { 0, 366, 731, 1096 };
static unsigned short s_monthDays[2][12] = {
    { 0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334 },
    { 0, 31, 60, 91, 121, 152, 182, 213, 244, 274, 305, 335 }
};

static inline unsigned char toBcd(unsigned int v) {
    return (unsigned char)((((int)(v / 10) % 10) << 4) | (v % 10));
}

unsigned char decodeClock(CdClock *out, unsigned long long raw) {
    unsigned int secs = (unsigned int)raw;
    unsigned int days = secs / 86400;
    unsigned int rem = secs % 86400;
    unsigned int sec = rem % 60;
    unsigned int mins = rem / 60;
    unsigned int min = mins % 60;
    unsigned int hour = mins / 60;

    unsigned int quad = days / 1461;
    unsigned int dayInQuad = days % 1461;
    unsigned int y;
    for (y = 0; y < 3; ++y) {
        if (dayInQuad < s_yearDays[y + 1]) {
            break;
        }
    }
    unsigned int year = y + quad * 4;
    unsigned int dayOfYear = dayInQuad - s_yearDays[y];
    const unsigned short *md = (year == 0) ? s_monthDays[1] : s_monthDays[0];
    unsigned int m;
    for (m = 0; m < 11; ++m) {
        if (dayOfYear < md[m + 1]) {
            break;
        }
    }
    dayOfYear -= md[m];
    unsigned int day = dayOfYear + 1;
    unsigned int month = m + 1;

    out->stat = (unsigned char)(raw >> 32);
    out->second = toBcd(sec);
    out->minute = toBcd(min);
    out->hour = toBcd(hour);
    out->pad = 0;
    out->day = toBcd(day);
    out->month = toBcd(month);
    out->year = toBcd(year);
    return out->stat;
}

unsigned char decodeClockLocal(CdClock *out, unsigned long long raw) {
    unsigned char st = decodeClock(out, raw);
#if GT3_SDK_224
    pdistd::convertGmt((sceCdCLOCK *)out);
#else
    sceScfGetGMTfromRTC((sceCdCLOCK *)out);
#endif
    return st;
}

unsigned char decodeClockGmt(CdClock *out, unsigned long long raw) {
    unsigned char st = decodeClock(out, raw);
#if GT3_SDK_224
    pdistd::convertLocal((sceCdCLOCK *)out);
#else
    sceScfGetLocalTimefromRTC((sceCdCLOCK *)out);
#endif
    return st;
}

} /* namespace pdicdvd */
