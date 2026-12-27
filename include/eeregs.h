/* Clean-room PlayStation 2 Emotion Engine hardware register map. */
#ifndef _PS2SDK_EEREGS_H
#define _PS2SDK_EEREGS_H

#include <eetypes.h>

/* INTC registers */
#define INTC_STAT ((volatile u_int *)0x1000f000)
#define INTC_MASK ((volatile u_int *)0x1000f010)

/* Timer registers */
#define T3_MODE   ((volatile u_int *)0x10001810)

/* IPU registers */
#define IPU_CMD   ((volatile u_long *)0x10002000)
#define IPU_CTRL  ((volatile u_int *)0x10002010)
#define IPU_BP    ((volatile u_int *)0x10002020)
#define IPU_TOP   ((volatile u_long *)0x10002030)
#define IPU_IN_FIFO  ((volatile u_long128 *)0x10007010)
#define IPU_OUT_FIFO ((volatile u_long128 *)0x10007000)

/* GIF / VIF registers */
#define GIF_CTRL  ((volatile u_int *)0x10003000)
#define GIF_MODE  ((volatile u_int *)0x10003010)
#define GIF_STAT  ((volatile u_int *)0x10003020)
#define VIF0_STAT  ((volatile u_int *)0x10003800)
#define VIF0_FBRST ((volatile u_int *)0x10003810)
#define VIF0_ERR   ((volatile u_int *)0x10003820)
#define VIF0_MARK  ((volatile u_int *)0x10003830)
#define VIF0_FIFO  ((volatile u_long128 *)0x10004000)
#define VIF1_STAT  ((volatile u_int *)0x10003c00)
#define VIF1_FBRST ((volatile u_int *)0x10003c10)
#define VIF1_ERR  ((volatile u_int *)0x10003c20)
#define VIF1_CODE ((volatile u_int *)0x10003c80)
#define VIF1_FIFO ((volatile u_long128 *)0x10005000)

/* DMAC channel registers */
#define D0_CHCR ((volatile u_int *)0x10008000)
#define D1_CHCR ((volatile u_int *)0x10009000)
#define D1_MADR ((volatile u_int *)0x10009010)
#define D1_QWC  ((volatile u_int *)0x10009020)
#define D1_TADR ((volatile u_int *)0x10009030)
#define D2_CHCR ((volatile u_int *)0x1000a000)
#define D2_MADR ((volatile u_int *)0x1000a010)
#define D2_QWC  ((volatile u_int *)0x1000a020)
#define D2_TADR ((volatile u_int *)0x1000a030)
#define D3_CHCR ((volatile u_int *)0x1000b000)
#define D3_MADR ((volatile u_int *)0x1000b010)
#define D3_QWC  ((volatile u_int *)0x1000b020)
#define D4_CHCR ((volatile u_int *)0x1000b400)
#define D4_MADR ((volatile u_int *)0x1000b410)
#define D4_QWC  ((volatile u_int *)0x1000b420)
#define D4_TADR ((volatile u_int *)0x1000b430)
#define D5_CHCR ((volatile u_int *)0x1000c000)
#define D6_CHCR ((volatile u_int *)0x1000c400)
#define D7_CHCR ((volatile u_int *)0x1000c800)
#define D8_CHCR ((volatile u_int *)0x1000d000)
#define D8_MADR ((volatile u_int *)0x1000d010)
#define D8_QWC  ((volatile u_int *)0x1000d020)
#define D8_SADR ((volatile u_int *)0x1000d080)
#define D9_CHCR ((volatile u_int *)0x1000d400)
#define D9_MADR ((volatile u_int *)0x1000d410)
#define D9_QWC  ((volatile u_int *)0x1000d420)
#define D9_SADR ((volatile u_int *)0x1000d480)

/* DMAC common registers */
#define D_CTRL  ((volatile u_int *)0x1000e000)
#define D_STAT  ((volatile u_int *)0x1000e010)
#define D_PCR   ((volatile u_int *)0x1000e020)
#define D_SQWC  ((volatile u_int *)0x1000e030)
#define D_RBSR  ((volatile u_int *)0x1000e040)
#define D_RBOR  ((volatile u_int *)0x1000e050)
#define D_STADR ((volatile u_int *)0x1000e060)
#define D_ENABLER ((volatile u_int *)0x1000f520)
#define D_ENABLEW ((volatile u_int *)0x1000f590)

/* DMAC bitfields */
#define D_CHCR_DIR_M 0x00000001
#define D_CHCR_MOD_M 0x0000000c
#define D_CHCR_ASP_M 0x00000030
#define D_CHCR_TTE_M 0x00000040
#define D_CHCR_TIE_M 0x00000080
#define D_CHCR_STR_M 0x00000100
#define D_STAT_CIS5_M 0x00000020

typedef struct {
    unsigned DIR : 1;
    unsigned p0  : 1;
    unsigned MOD : 2;
    unsigned ASP : 2;
    unsigned TTE : 1;
    unsigned TIE : 1;
    unsigned STR : 1;
    unsigned p1  : 7;
    unsigned TAG : 16;
} tD_CHCR;

typedef struct {
    unsigned DMAE : 1;
    unsigned RELE : 1;
    unsigned MFD  : 2;
    unsigned STS  : 2;
    unsigned STD  : 2;
    unsigned RCYC : 3;
    unsigned p0   : 21;
} tD_CTRL;

typedef struct {
    unsigned SQWC : 8;
    unsigned p0   : 8;
    unsigned TQWC : 8;
    unsigned p1   : 8;
} tD_SQWC;

typedef struct {
    unsigned RMSK : 31;
    unsigned p0   : 1;
} tD_RBSR;

typedef struct {
    unsigned ADDR : 31;
    unsigned p0   : 1;
} tD_RBOR;

typedef struct {
    unsigned ADDR : 31;
    unsigned p0   : 1;
} tD_STADR;

/* GS privileged registers */
#define GS_PMODE    ((volatile u_long *)0x12000000)
#define GS_SMODE2   ((volatile u_long *)0x12000020)
#define GS_DISPFB1  ((volatile u_long *)0x12000070)
#define GS_DISPLAY1 ((volatile u_long *)0x12000080)
#define GS_DISPFB2  ((volatile u_long *)0x12000090)
#define GS_DISPLAY2 ((volatile u_long *)0x120000a0)
#define GS_EXTBUF   ((volatile u_long *)0x120000b0)
#define GS_EXTDATA  ((volatile u_long *)0x120000c0)
#define GS_EXTWRITE ((volatile u_long *)0x120000d0)
#define GS_BGCOLOR  ((volatile u_long *)0x120000e0)
#define GS_CSR      ((volatile u_long *)0x12001000)
#define GS_IMR      ((volatile u_long *)0x12001010)
#define GS_BUSDIR   ((volatile u_long *)0x12001040)
#define GS_SIGLBLID ((volatile u_long *)0x12001080)

#endif /* _PS2SDK_EEREGS_H */
