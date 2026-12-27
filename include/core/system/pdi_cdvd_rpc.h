#ifndef CORE_SYSTEM_PDI_CDVD_RPC_H
#define CORE_SYSTEM_PDI_CDVD_RPC_H

// Clock fields are packed BCD, as the drive reports them.
struct CdClock {
    unsigned char stat;
    unsigned char second;
    unsigned char minute;
    unsigned char hour;
    unsigned char pad;
    unsigned char day;
    unsigned char month;
    unsigned char year;
};

namespace pdicdvd {
void stop();
void setClock(const CdClock *clk);
unsigned long long readClockRaw();
unsigned char decodeClock(CdClock *out, unsigned long long raw);
unsigned char decodeClockLocal(CdClock *out, unsigned long long raw);
unsigned char decodeClockGmt(CdClock *out, unsigned long long raw);
int readSync(void *buf, unsigned int lsn, int bytes, int mode);
}

#endif
