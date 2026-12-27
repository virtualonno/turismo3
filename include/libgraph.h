/* Clean-room PlayStation 2 Graphics Synthesizer Library (libgraph) ABI header. */
#ifndef _PS2SDK_LIBGRAPH_H
#define _PS2SDK_LIBGRAPH_H

#include <eetypes.h>
#include <eestruct.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SCE_GS_NOINTERLACE 0
#define SCE_GS_INTERLACE   1
#define SCE_GS_FIELD       0
#define SCE_GS_FRAME       1
#define SCE_GS_NTSC        2
#define SCE_GS_PAL         3

#define SCE_GS_PSMCT32  0
#define SCE_GS_PSMCT24  1
#define SCE_GS_PSMCT16  2
#define SCE_GS_PSMCT16S 10
#define SCE_GS_PSMZ32   48
#define SCE_GS_PSMZ24   49
#define SCE_GS_PSMZ16   50
#define SCE_GS_PSMZ16S  58

typedef struct {
    short sceGsInterMode;
    short sceGsOutMode;
    short sceGsFFMode;
    short sceGsVersion;
    int (*sceGsVSCfunc)(int);
    int sceGsVSCid;
} sceGsGParam __attribute__((aligned(16)));

typedef struct {
    sceGsPmode pmode;
    sceGsSmode2 smode2;
    sceGsDispfb dispfb;
    sceGsDisplay display;
    sceGsBgcolor bgcolor;
} sceGsDispEnv;

typedef struct {
    sceGsFrame frame1;
    u_long frame1addr;
    sceGsZbuf zbuf1;
    long zbuf1addr;
    sceGsXyoffset xyoffset1;
    long xyoffset1addr;
    sceGsScissor scissor1;
    long scissor1addr;
    sceGsPrmodecont prmodecont;
    long prmodecontaddr;
    sceGsColclamp colclamp;
    long colclampaddr;
    sceGsDthe dthe;
    long dtheaddr;
    sceGsTest test1;
    long test1addr;
} sceGsDrawEnv1 __attribute__((aligned(16)));

typedef struct {
    sceGsTest testa;
    long testaaddr;
    sceGsPrim prim;
    long primaddr;
    sceGsRgbaq rgbaq;
    long rgbaqaddr;
    sceGsXyz xyz2a;
    long xyz2aaddr;
    sceGsXyz xyz2b;
    long xyz2baddr;
    sceGsTest testb;
    long testbaddr;
} sceGsClear __attribute__((aligned(16)));

typedef struct {
    sceGsDispEnv disp[2];
    sceGifTag giftag0;
    sceGsDrawEnv1 draw0;
    sceGsClear clear0;
    sceGifTag giftag1;
    sceGsDrawEnv1 draw1;
    sceGsClear clear1;
} sceGsDBuff __attribute__((aligned(16)));

typedef struct {
    sceGsFrame frame2;
    u_long frame2addr;
    sceGsZbuf zbuf2;
    long zbuf2addr;
    sceGsXyoffset xyoffset2;
    long xyoffset2addr;
    sceGsScissor scissor2;
    long scissor2addr;
    sceGsPrmodecont prmodecont;
    long prmodecontaddr;
    sceGsColclamp colclamp;
    long colclampaddr;
    sceGsDthe dthe;
    long dtheaddr;
    sceGsTest test2;
    long test2addr;
} sceGsDrawEnv2 __attribute__((aligned(16)));

typedef struct {
    sceGsDispEnv disp[2];
    sceGifTag giftag0;
    sceGsDrawEnv1 draw01;
    sceGsDrawEnv2 draw02;
    sceGsClear clear0;
    sceGifTag giftag1;
    sceGsDrawEnv1 draw11;
    sceGsDrawEnv2 draw12;
    sceGsClear clear1;
} sceGsDBuffDc __attribute__((aligned(16)));

typedef struct {
    u_long alpha1;
    long alpha1addr;
    u_long pabe;
    long pabeaddr;
    u_long texa;
    long texaaddr;
    u_long fba1;
    long fba1addr;
} sceGsAlphaEnv __attribute__((aligned(16)));

typedef struct {
    u_long alpha2;
    long alpha2addr;
    u_long pabe;
    long pabeaddr;
    u_long texa;
    long texaaddr;
    u_long fba2;
    long fba2addr;
} sceGsAlphaEnv2 __attribute__((aligned(16)));

typedef struct {
    sceGsTexflush texflush;
    long texflushaddr;
    sceGsTex1 tex11;
    long tex11addr;
    sceGsTex0 tex01;
    long tex01addr;
    sceGsClamp clamp1;
    long clamp1addr;
} sceGsTexEnv __attribute__((aligned(16)));

typedef struct {
    sceGsTexflush texflush;
    long texflushaddr;
    sceGsTex1 tex12;
    long tex12addr;
    sceGsTex0 tex02;
    long tex02addr;
    sceGsClamp clamp2;
    long clamp2addr;
} sceGsTexEnv2 __attribute__((aligned(16)));

typedef struct {
    sceGifTag giftag1;
    sceGsBitbltbuf bitbltbuf;
    long bitbltbufaddr;
    sceGsTrxpos trxpos;
    long trxposaddr;
    sceGsTrxreg trxreg;
    long trxregaddr;
    sceGsTrxdir trxdir;
    long trxdiraddr;
    sceGifTag giftag2;
} sceGsLoadImage __attribute__((aligned(16)));

typedef struct {
    u_int vifcode[4];
    sceGifTag giftag;
    sceGsBitbltbuf bitbltbuf;
    long bitbltbufaddr;
    sceGsTrxpos trxpos;
    long trxposaddr;
    sceGsTrxreg trxreg;
    long trxregaddr;
    sceGsFinish finish;
    long finishaddr;
    sceGsTrxdir trxdir;
    long trxdiraddr;
} sceGsStoreImage __attribute__((aligned(16)));

void sceGsResetGraph(short mode, short inter, short omode, short ffmode);
sceGsGParam *sceGsGetGParam(void);
void sceGsResetPath(void);
void sceGsSetDefDispEnv(sceGsDispEnv *disp, short psm, short w, short h, short dx, short dy);
void sceGsPutDispEnv(sceGsDispEnv *disp);
int sceGsSetDefDrawEnv(sceGsDrawEnv1 *draw, short psm, short w, short h, short ztest, short zpsm);
int sceGsSetDefDrawEnv2(sceGsDrawEnv2 *draw, short psm, short w, short h, short ztest, short zpsm);
int sceGsSetDefClear(sceGsClear *clear, short ztest, short x, short y, short w, short h,
                     u_char r, u_char g, u_char b, u_char a, u_int z);
int sceGsSetDefClear2(sceGsClear *clear, short ztest, short x, short y, short w, short h,
                      u_char r, u_char g, u_char b, u_char a, u_int z);
int sceGsPutDrawEnv(sceGifTag *giftag);
void sceGsSetDefDBuff(sceGsDBuff *db, short psm, short w, short h, short ztest, short zpsm, short clear);
void sceGsSetDefDBuffDc(sceGsDBuffDc *db, short psm, short w, short h, short ztest, short zpsm, short clear);
int sceGsSwapDBuff(sceGsDBuff *db, int id);
int sceGsSwapDBuffDc(sceGsDBuffDc *db, int id);
int sceGsSyncV(int mode);
int sceGsSyncPath(int mode, u_short timeout);
int sceGsSetDefTexEnv(sceGsTexEnv *tp, short flush, short tbp0, short tbw, short psm,
                      short w, short h, short tfx, short cbp, short cpsm, short cld, short filter);
int sceGsSetDefTexEnv2(sceGsTexEnv2 *tp, short flush, short tbp0, short tbw, short psm,
                       short w, short h, short tfx, short cbp, short cpsm, short cld, short filter);
int sceGsSetDefLoadImage(sceGsLoadImage *lp, short dbp, short dbw, short dpsm,
                         short x, short y, short w, short h);
int sceGsSetDefStoreImage(sceGsStoreImage *sp, short sbp, short sbw, short spsm,
                          short x, short y, short w, short h);
int sceGsExecLoadImage(sceGsLoadImage *lp, u_long128 *srcaddr);
int sceGsExecStoreImage(sceGsStoreImage *sp, u_long128 *dstaddr);
int (*sceGsSyncVCallback(int (*func)(int)))(int);
int sceGsSetDefAlphaEnv(sceGsAlphaEnv *ap, short pabe);
int sceGsSetDefAlphaEnv2(sceGsAlphaEnv2 *ap, short pabe);
void sceGsSetHalfOffset(sceGsDrawEnv1 *draw, short refx, short refy, short half);
void sceGsSetHalfOffset2(sceGsDrawEnv2 *draw, short refx, short refy, short half);
u_int sceGsPutIMR(u_int imr);
u_int sceGsGetIMR(void);
u_int isceGsPutIMR(u_int imr);
u_int isceGsGetIMR(void);

#ifdef __cplusplus
}
#endif

#endif /* _PS2SDK_LIBGRAPH_H */
