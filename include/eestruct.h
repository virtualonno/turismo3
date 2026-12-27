/* Clean-room PlayStation 2 GS/GIF/DMA hardware packet structures. */
#ifndef _PS2SDK_EESTRUCT_H
#define _PS2SDK_EESTRUCT_H

#include <eetypes.h>

typedef struct {
    u_long NLOOP : 15;
    u_long EOP   : 1;
    u_long pad16 : 16;
    u_long id    : 14;
    u_long PRE   : 1;
    u_long PRIM  : 11;
    u_long FLG   : 2;
    u_long NREG  : 4;
    u_long REGS0 : 4;
    u_long REGS1 : 4;
    u_long REGS2 : 4;
    u_long REGS3 : 4;
    u_long REGS4 : 4;
    u_long REGS5 : 4;
    u_long REGS6 : 4;
    u_long REGS7 : 4;
    u_long REGS8 : 4;
    u_long REGS9 : 4;
    u_long REGS10: 4;
    u_long REGS11: 4;
    u_long REGS12: 4;
    u_long REGS13: 4;
    u_long REGS14: 4;
    u_long REGS15: 4;
} sceGifTag __attribute__((aligned(16)));

typedef struct {
    u_long EN1   : 1;
    u_long EN2   : 1;
    u_long CRTMD : 3;
    u_long MMOD  : 1;
    u_long AMOD  : 1;
    u_long SLBG  : 1;
    u_long ALP   : 8;
    u_long p0    : 16;
    u_int  p1;
} sceGsPmode;

typedef struct {
    u_long INT  : 1;
    u_long FFMD : 1;
    u_long DPMS : 2;
    u_long p0   : 28;
    u_int  p1;
} sceGsSmode2;

typedef struct {
    u_long FBP : 9;
    u_long FBW : 6;
    u_long PSM : 5;
    u_long p0  : 12;
    u_long DBX : 11;
    u_long DBY : 11;
    u_long p1  : 10;
} sceGsDispfb;

typedef struct {
    u_long DX   : 12;
    u_long DY   : 11;
    u_long MAGH : 4;
    u_long MAGV : 2;
    u_long p0   : 3;
    u_long DW   : 12;
    u_long DH   : 11;
    u_long p1   : 9;
} sceGsDisplay;

typedef struct {
    u_long R  : 8;
    u_long G  : 8;
    u_long B  : 8;
    u_long p0 : 8;
    u_int  p1;
} sceGsBgcolor;

typedef struct {
    u_long FBP   : 9;
    u_long pad09 : 7;
    u_long FBW   : 6;
    u_long pad22 : 2;
    u_long PSM   : 6;
    u_long pad30 : 2;
    u_long FBMSK : 32;
} sceGsFrame;

typedef struct {
    u_long ZBP   : 9;
    u_long pad09 : 15;
    u_long PSM   : 4;
    u_long pad28 : 4;
    u_long ZMSK  : 1;
    u_long pad33 : 31;
} sceGsZbuf;

typedef struct {
    u_long OFX   : 16;
    u_long pad16 : 16;
    u_long OFY   : 16;
    u_long pad48 : 16;
} sceGsXyoffset;

typedef struct {
    u_long SCAX0 : 11;
    u_long pad11 : 5;
    u_long SCAX1 : 11;
    u_long pad27 : 5;
    u_long SCAY0 : 11;
    u_long pad43 : 5;
    u_long SCAY1 : 11;
    u_long pad59 : 5;
} sceGsScissor;

typedef struct {
    u_long ATE   : 1;
    u_long ATST  : 3;
    u_long AREF  : 8;
    u_long AFAIL : 2;
    u_long DATE  : 1;
    u_long DATM  : 1;
    u_long ZTE   : 1;
    u_long ZTST  : 2;
    u_long pad19 : 45;
} sceGsTest;

typedef struct {
    u_long A     : 2;
    u_long B     : 2;
    u_long C     : 2;
    u_long D     : 2;
    u_long pad08 : 24;
    u_long FIX   : 8;
    u_long pad40 : 24;
} sceGsAlpha;

typedef struct {
    u_long PRIM  : 3;
    u_long IIP   : 1;
    u_long TME   : 1;
    u_long FGE   : 1;
    u_long ABE   : 1;
    u_long AA1   : 1;
    u_long FST   : 1;
    u_long CTXT  : 1;
    u_long FIX   : 1;
    u_long pad11 : 53;
} sceGsPrim;

typedef struct {
    u_int R : 8;
    u_int G : 8;
    u_int B : 8;
    u_int A : 8;
    float Q;
} sceGsRgbaq;

typedef struct {
    u_long X : 16;
    u_long Y : 16;
    u_long Z : 32;
} sceGsXyz;

typedef struct {
    u_long AC    : 1;
    u_long pad01 : 63;
} sceGsPrmodecont;

typedef struct {
    u_long CLAMP : 1;
    u_long pad01 : 63;
} sceGsColclamp;

typedef struct {
    u_long DTHE  : 1;
    u_long pad01 : 63;
} sceGsDthe;

typedef struct {
    u_long SBP   : 14;
    u_long pad14 : 2;
    u_long SBW   : 6;
    u_long pad22 : 2;
    u_long SPSM  : 6;
    u_long pad30 : 2;
    u_long DBP   : 14;
    u_long pad46 : 2;
    u_long DBW   : 6;
    u_long pad54 : 2;
    u_long DPSM  : 6;
    u_long pad62 : 2;
} sceGsBitbltbuf;

typedef struct {
    u_long SSAX  : 11;
    u_long pad11 : 5;
    u_long SSAY  : 11;
    u_long pad27 : 5;
    u_long DSAX  : 11;
    u_long pad43 : 5;
    u_long DSAY  : 11;
    u_long DIR   : 2;
    u_long pad61 : 3;
} sceGsTrxpos;

typedef struct {
    u_long RRW   : 12;
    u_long pad12 : 20;
    u_long RRH   : 12;
    u_long pad44 : 20;
} sceGsTrxreg;

typedef struct {
    u_long XDR   : 2;
    u_long pad02 : 62;
} sceGsTrxdir;

typedef struct {
    u_long pad00;
} sceGsFinish;

typedef struct {
    u_long pad00;
} sceGsTexflush;

typedef struct {
    u_long LCM   : 1;
    u_long pad01 : 1;
    u_long MXL   : 3;
    u_long MMAG  : 1;
    u_long MMIN  : 3;
    u_long MTBA  : 1;
    u_long pad10 : 9;
    u_long L     : 2;
    u_long pad21 : 11;
    u_long K     : 12;
    u_long pad44 : 20;
} sceGsTex1;

typedef struct {
    u_long TBP0 : 14;
    u_long TBW  : 6;
    u_long PSM  : 6;
    u_long TW   : 4;
    u_long TH   : 4;
    u_long TCC  : 1;
    u_long TFX  : 2;
    u_long CBP  : 14;
    u_long CPSM : 4;
    u_long CSM  : 1;
    u_long CSA  : 5;
    u_long CLD  : 3;
} sceGsTex0;

typedef struct {
    u_long WMS   : 2;
    u_long WMT   : 2;
    u_long MINU  : 10;
    u_long MAXU  : 10;
    u_long MINV  : 10;
    u_long MAXV  : 10;
    u_long pad44 : 20;
} sceGsClamp;

#endif /* _PS2SDK_EESTRUCT_H */
