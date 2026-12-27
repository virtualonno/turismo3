#include "core/system/pdi_client_rpc.h"
#include "gt3/edition.h"
#include <libcdvd.h>
#include <libscf.h>

// Clock conversion semaphore and routines were added after the Japanese release.
#if GT3_SDK_224
namespace pdistd {
int clockSema = -1;
void releaseGmtClock();
void releaseLocalClock();

void initClockSema() {
    if (clockSema < 0) clockSema = pdistdCreateSema(1);
}

void convertGmt(sceCdCLOCK *clock) {
    WaitSema(clockSema);
    sceScfGetGMTfromRTC(clock);
    releaseGmtClock();
}

void releaseGmtClock() { pdistdSignalSema(clockSema); }

void convertLocal(sceCdCLOCK *clock) {
    WaitSema(clockSema);
    sceScfGetLocalTimefromRTC(clock);
    releaseLocalClock();
}

void releaseLocalClock() { pdistdSignalSema(clockSema); }
} // namespace pdistd
#endif
