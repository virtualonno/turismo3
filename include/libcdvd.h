/* Clean-room PlayStation 2 CD/DVD Library (libcdvd) ABI header. */
#ifndef _PS2SDK_LIBCDVD_H
#define _PS2SDK_LIBCDVD_H

#include <eetypes.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifndef btoi
#define btoi(b) ((b) / 16 * 10 + (b) % 16)
#endif
#ifndef itob
#define itob(i) ((i) / 10 * 16 + (i) % 10)
#endif

#define SCECdComplete 0x02
#define SCECdNotReady 0x06

#define SCECdINIT 0x00
#define SCECdINoD 0x01
#define SCECdEXIT 0x05

#define SCECdSecS2048 0
#define SCECdSecS2328 1
#define SCECdSecS2340 2

#define SCECdFuncRead    1
#define SCECdFuncSeek    4
#define SCECdFuncStandby 5
#define SCECdFuncStop    6
#define SCECdFuncPause   7
#define SCECdFuncBreak   8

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

typedef struct {
    u_char minute;
    u_char second;
    u_char sector;
    u_char track;
} sceCdlLOCCD;

typedef struct {
    u_int lsn;
    u_int size;
    char name[16];
    u_char date[8];
} sceCdlFILE;

typedef struct {
    u_char trycount;
    u_char spindlctrl;
    u_char datapattern;
    u_char pad;
} sceCdRMode;

typedef struct {
    u_int lbn;
    u_int sectors;
    u_int buf;
} sceCdRChain;

int sceCdInit(int init_mode);
int sceCdInitEeCB(int priority, void *stackAddr, int stackSize);
int sceCdMmode(int media);
int sceCdSync(int mode);
int sceCdRead(u_int lbn, u_int sectors, void *buf, sceCdRMode *mode);
int sceCdSeek(u_int lbn);
int sceCdStandby(void);
int sceCdStop(void);
int sceCdPause(void);
int sceCdSearchFile(sceCdlFILE *fp, const char *name);
int sceCdGetError(void);
int sceCdGetDiskType(void);
int sceCdDiskReady(int mode);
int sceCdStatus(void);
int sceCdBreak(void);
int sceCdReadClock(sceCdCLOCK *rtc);
sceCdlLOCCD *sceCdIntToPos(int i, sceCdlLOCCD *p);
int sceCdPosToInt(sceCdlLOCCD *p);
u_int sceCdGetReadPos(void);
int sceCdGetToc(u_char *toc);
int sceCdReadIOPm(u_int lbn, u_int sectors, void *buf, sceCdRMode *mode);
int sceCdReadChain(sceCdRChain *read_tag, sceCdRMode *mode);
int sceCdTrayReq(int param, u_int *traychk);
int sceCdChangeThreadPriority(int prio);
int sceCdPowerOff(int *stat);
void (*sceCdCallback(void (*func)(int)))(int);

#ifdef __cplusplus
}
#endif

#endif /* _PS2SDK_LIBCDVD_H */
