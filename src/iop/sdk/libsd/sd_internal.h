#ifndef SD_INTERNAL_H
#define SD_INTERNAL_H

#include "iop/types.h"
#include "iop/libsd.h"
#include "iop/loadcore.h"

typedef struct {
    int flags;
    u_short dAPF1;
    u_short dAPF2;
    u_short vIIR;
    u_short vCOMB1;
    u_short vCOMB2;
    u_short vCOMB3;
    u_short vCOMB4;
    u_short vWALL;
    u_short vAPF1;
    u_short vAPF2;
    u_short mLSAME;
    u_short mRSAME;
    u_short mLCOMB1;
    u_short mRCOMB1;
    u_short mLCOMB2;
    u_short mRCOMB2;
    u_short dLSAME;
    u_short dRSAME;
    u_short mLDIFF;
    u_short mRDIFF;
    u_short mLCOMB3;
    u_short mRCOMB3;
    u_short mLCOMB4;
    u_short mRCOMB4;
    u_short dLDIFF;
    u_short dRDIFF;
    u_short mLAPF1;
    u_short mRAPF1;
    u_short mLAPF2;
    u_short mRAPF2;
    u_short vLIN;
    u_short vRIN;
} SdRevParam;

typedef struct {
    int mode;
    void *arg;
} SdIntrData;

/* Export table symbol from exports.s */
extern struct export_table _exp_libsd;

/* Initialized tables & state (.data) */
extern u_int g_sd_rev_startaddr[10];
extern u_int g_sd_rev_workareasize[10];
extern SdRevParam g_sd_rev_param[10];

extern sceSdEffectAttr g_sd_effect_attr[2];
extern int g_sd_init_flag;
extern sceSdIRQCallback g_sd_irq_cb;
extern volatile sceSdSpu2IntrHandler g_sd_spu2_intr;
extern void *g_sd_spu2_intr_arg;
extern volatile sceSdTransIntrHandler g_sd_trans_intr[2];
extern SdIntrData g_sd_trans_intr_data[2];

extern volatile u_short *g_sd_spu2_base;
extern volatile u_int *g_sd_dpcr;
extern volatile u_int *g_sd_spu_delay;
extern u_int g_sd_trans_addr[2];
extern int g_sd_trans_mode[2];
extern volatile int g_sd_trans_status[2];

/* Shared libsd module state (alphabetically ordered for linker layout) */
extern int g_sd_core;
extern int g_sd_dma_finish[2];
extern volatile int g_sd_evf[2];
extern u_int g_sd_rev_addr[2];
extern volatile sceSdTransCallback g_sd_trans_cb[2];
extern u_int g_sd_write_ee_buf;

/* Internal functions */
extern void _sd_set_rev_attr(SdRevParam *rp);
extern u_int _sd_get_eea(int core);

extern void _sd_init_dma_regs(void);
extern void _sd_init_spdif(int ps1_mode);
extern void _sd_init_hw(void);
extern void _sd_init_core(int flag);
extern void _sd_init_ps1(void);

extern int _sd_init_soft(int flag);

extern int _sd_reset(int flag);
extern void _sd_set_rev_reg_addr(int reg, u_int val);
extern void _sd_set_addr(int reg, u_int addr, int is_byte_addr);
extern void _sd_dma_write_mode(int ch);
extern void _sd_dma_read_mode(int ch);
extern void _sd_wait_loop(int count);
extern void _sd_wait(int count);
extern int _sd_dma_ctrl(int cmd, ...);
extern int _sd_io_write(u_char *addr, u_int size, int ch);
extern int _sd_dma_intr_handler(void *arg);
extern int _sd_block_stop(int ch);
extern u_int _sd_block_stat(int ch);
extern int _sd_block_write_from(u_char *addr, u_int size, short ch, u_short mode, u_char *start_addr);
extern int _sd_block_write(u_char *addr, u_int size, short ch, u_short mode);
extern int _sd_block_read(u_char *addr, u_int size, short ch, u_short mode);
extern int _sd_voice_write(int ch, u_char *addr, u_int size);
extern int _sd_voice_read(int ch, u_char *addr, u_int size);

extern void _sd_init_voices(void);

#endif /* SD_INTERNAL_H */
