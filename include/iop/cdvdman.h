#ifndef IOP_CDVDMAN_H
#define IOP_CDVDMAN_H

#include "iop/types.h"

#define SCECdSecS2048 0
#define SCECdSpinMax  0
#define SCECdComplete 0x02

#define SCECdTrayOpen  0
#define SCECdTrayClose 1
#define SCECdTrayChk   2

#ifndef btoi
#define btoi(b) ((b) / 16 * 10 + (b) % 16)
#endif

typedef struct {
    u_char trycount;
    u_char spindlctrl;
    u_char datapattern;
    u_char pad;
} sceCdRMode;

typedef struct {
    u_char stat;
    u_char second;
    u_char minute;
    u_char hour;
    u_char pad;
    u_char day;
    u_char month;
    u_char year;
} sceCdCLOCK;

typedef void (*sceCdCBFunc)(int reason);

extern int sceCdRead(u_int lbn, u_int sectors, void *buf, sceCdRMode *mode);
extern int sceCdGetError(void);
extern int sceCdDiskReady(int mode);
extern int sceCdTrayReq(int param, u_int *traychk);
extern int sceCdRI(u_char *buf, u_int *stat);
extern int sceCdReadClock(sceCdCLOCK *rtc);
extern sceCdCBFunc sceCdCallback(sceCdCBFunc func);
extern int sceCdBreak(void);
extern int sceCdRC(sceCdCLOCK *clock);
extern int sceCdRM(char *buf, u_int *stat);

#endif /* IOP_CDVDMAN_H */
