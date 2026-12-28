#ifndef IOP_LIBSD_H
#define IOP_LIBSD_H

#include "iop/types.h"

/* Core selectors */
#define SD_CORE_0 0
#define SD_CORE_1 1
#define SD_CORE_MAX 2

/* Voice selector encoding (bits 1..5) */
#define SD_VOICE(v) ((v) << 1)
#define SD_VOICE_ALL (0x1f << 1)

/* Init flags */
#define SD_INIT_COLD 0
#define SD_INIT_HOT  1

/* Voice parameter registers */
#define SD_VP_VOLL   (0x00 << 8)
#define SD_VP_VOLR   (0x01 << 8)
#define SD_VP_PITCH  (0x02 << 8)
#define SD_VP_ADSR1  (0x03 << 8)
#define SD_VP_ADSR2  (0x04 << 8)
#define SD_VP_ENVX   (0x05 << 8)
#define SD_VP_VOLXL  (0x06 << 8)
#define SD_VP_VOLXR  (0x07 << 8)

/* Core parameter registers */
#define SD_P_MMIX    (0x08 << 8)
#define SD_P_MVOLL   ((0x09 << 8) + (0x01 << 7))
#define SD_P_MVOLR   ((0x0a << 8) + (0x01 << 7))
#define SD_P_EVOLL   ((0x0b << 8) + (0x01 << 7))
#define SD_P_EVOLR   ((0x0c << 8) + (0x01 << 7))
#define SD_P_AVOLL   ((0x0d << 8) + (0x01 << 7))
#define SD_P_AVOLR   ((0x0e << 8) + (0x01 << 7))
#define SD_P_BVOLL   ((0x0f << 8) + (0x01 << 7))
#define SD_P_BVOLR   ((0x10 << 8) + (0x01 << 7))
#define SD_P_MVOLXL  ((0x11 << 8) + (0x01 << 7))
#define SD_P_MVOLXR  ((0x12 << 8) + (0x01 << 7))

/* Switch registers */
#define SD_S_PMON    (0x13 << 8)
#define SD_S_NON     (0x14 << 8)
#define SD_S_KON     (0x15 << 8)
#define SD_S_KOFF    (0x16 << 8)
#define SD_S_ENDX    (0x17 << 8)
#define SD_S_VMIXL   (0x18 << 8)
#define SD_S_VMIXEL  (0x19 << 8)
#define SD_S_VMIXR   (0x1a << 8)
#define SD_S_VMIXER  (0x1b << 8)

/* Address registers */
#define SD_A_ESA     (0x1c << 8)
#define SD_A_EEA     (0x1d << 8)
#define SD_A_TSA     (0x1e << 8)
#define SD_A_IRQA    (0x1f << 8)
#define SD_VA_SSA    ((0x20 << 8) + (0x01 << 6))
#define SD_VA_LSAX   ((0x21 << 8) + (0x01 << 6))
#define SD_VA_NAX    ((0x22 << 8) + (0x01 << 6))

/* Core attribute selectors */
#define SD_C_EFFECT_ENABLE (1 << 1)
#define SD_C_IRQ_ENABLE    (2 << 1)
#define SD_C_MUTE_ENABLE   (3 << 1)
#define SD_C_NOISE_CLK     (4 << 1)
#define SD_C_SPDIF_MODE    (5 << 1)

/* SPDIF mode flags */
#define SD_SPDIF_OUT_PCM       0x0000
#define SD_SPDIF_OUT_BITSTREAM 0x0001
#define SD_SPDIF_OUT_BYPASS    0x0001
#define SD_SPDIF_OUT_OFF       0x0002
#define SD_SPDIF_MEDIA_CD      0x0000
#define SD_SPDIF_MEDIA_DVD     0x0080
#define SD_SPDIF_COPY_NORMAL   0x0000
#define SD_SPDIF_COPY_PROHIBIT 0x0800
#define SD_SPDIF_COPY_FREE     0x0400

/* Transfer modes */
#define SD_TRANS_MODE_WRITE      0
#define SD_TRANS_MODE_READ       1
#define SD_TRANS_MODE_STOP       2
#define SD_TRANS_MODE_WRITE_FROM 3
#define SD_TRANS_BY_DMA          (0 << 3)
#define SD_TRANS_BY_IO           (1 << 3)
#define SD_BLOCK_ONESHOT         (0 << 4)
#define SD_BLOCK_LOOP            (1 << 4)
#define SD_BLOCK_C0_VOICE1       (0x0 << 8)
#define SD_BLOCK_C0_VOICE3       (0x1 << 8)
#define SD_BLOCK_C1_SINL         (0x2 << 8)
#define SD_BLOCK_C1_SINR         (0x3 << 8)
#define SD_BLOCK_C1_VOICE1       (0x4 << 8)
#define SD_BLOCK_C1_VOICE3       (0x5 << 8)
#define SD_BLOCK_C0_MEMOUTL      (0x6 << 8)
#define SD_BLOCK_C0_MEMOUTR      (0x7 << 8)
#define SD_BLOCK_C0_MEMOUTEL     (0x8 << 8)
#define SD_BLOCK_C0_MEMOUTER     (0x9 << 8)
#define SD_BLOCK_C1_MEMOUTL      (0xa << 8)
#define SD_BLOCK_C1_MEMOUTR      (0xb << 8)
#define SD_BLOCK_C1_MEMOUTEL     (0xc << 8)
#define SD_BLOCK_C1_MEMOUTER     (0xd << 8)
#define SD_BLOCK_COUNT(n)        ((n) << 12)

/* Transfer status wait flags */
#define SD_TRANS_STATUS_CHECK 0
#define SD_TRANS_STATUS_WAIT  1

/* Effect (reverb) modes */
#define SD_REV_MODE_OFF      0
#define SD_REV_MODE_ROOM     1
#define SD_REV_MODE_STUDIO_A 2
#define SD_REV_MODE_STUDIO_B 3
#define SD_REV_MODE_STUDIO_C 4
#define SD_REV_MODE_HALL     5
#define SD_REV_MODE_SPACE    6
#define SD_REV_MODE_ECHO     7
#define SD_REV_MODE_DELAY    8
#define SD_REV_MODE_PIPE     9
#define SD_REV_MODE_MAX      10
#define SD_REV_MODE_CLEAR_WA 0x100

/* Batch command opcodes */
#define SD_BSET_PARAM  0x01
#define SD_BGET_PARAM  0x11
#define SD_BSET_SWITCH 0x02
#define SD_BGET_SWITCH 0x12
#define SD_BSET_ADDR   0x03
#define SD_BGET_ADDR   0x13
#define SD_BSET_CORE   0x04
#define SD_BGET_CORE   0x14
#define SD_WRITE_IOP   0x05
#define SD_WRITE_EE    0x06
#define SD_RETURN_EE   0x07

typedef struct {
    int core;
    int mode;
    short depth_L;
    short depth_R;
    int delay;
    int feedback;
} sceSdEffectAttr;

typedef struct {
    u_short func;
    u_short entry;
    u_int value;
} sceSdBatch;

typedef int (*sceSdTransCallback)(void);
typedef int (*sceSdIRQCallback)(void *);
typedef int (*sceSdTransIntrHandler)(int channel, void *data);
typedef int (*sceSdSpu2IntrHandler)(int core_bit, void *data);

/* Exported libsd v0x0104 functions (ordinals 0..27):
 *   0: start (module entry)
 *   1: _retonly
 *   2: sceSdQuit
 *   3: _retonly
 *   4: sceSdInit
 *   5: sceSdSetParam
 *   6: sceSdGetParam
 *   7: sceSdSetSwitch
 *   8: sceSdGetSwitch
 *   9: sceSdSetAddr
 *  10: sceSdGetAddr
 *  11: sceSdSetCoreAttr
 *  12: sceSdGetCoreAttr
 *  13: sceSdNote2Pitch
 *  14: sceSdPitch2Note
 *  15: sceSdProcBatch
 *  16: sceSdProcBatchEx
 *  17: sceSdVoiceTrans
 *  18: sceSdBlockTrans
 *  19: sceSdVoiceTransStatus
 *  20: sceSdBlockTransStatus
 *  21: sceSdSetTransCallback
 *  22: sceSdSetIRQCallback
 *  23: sceSdSetEffectAttr
 *  24: sceSdGetEffectAttr
 *  25: sceSdClearEffectWorkArea
 *  26: sceSdSetTransIntrHandler
 *  27: sceSdSetSpu2IntrHandler
 */
extern int sceSdQuit(void);
extern int sceSdInit(int flag);
extern void sceSdSetParam(u_short entry, u_short value);
extern u_short sceSdGetParam(u_short entry);
extern void sceSdSetSwitch(u_short entry, u_int value);
extern u_int sceSdGetSwitch(u_short entry);
extern void sceSdSetAddr(u_short entry, u_int value);
extern u_int sceSdGetAddr(u_short entry);
extern void sceSdSetCoreAttr(u_short entry, u_short value);
extern u_short sceSdGetCoreAttr(u_short entry);
extern u_short sceSdNote2Pitch(u_short center_note, u_short center_fine,
                               u_short note, short fine);
extern u_short sceSdPitch2Note(u_short center_note, u_short center_fine,
                               u_short pitch);
extern int sceSdProcBatch(sceSdBatch *batch, u_int *returns, u_int num);
extern int sceSdProcBatchEx(sceSdBatch *batch, u_int *returns, u_int num,
                            u_int voice);
extern int sceSdVoiceTrans(short channel, u_short mode, u_char *m_addr,
                           u_int s_addr, u_int size);
extern int sceSdBlockTrans(short channel, u_short mode, u_char *m_addr,
                           u_int size, ...);
extern u_int sceSdVoiceTransStatus(short channel, short flag);
extern u_int sceSdBlockTransStatus(short channel, short flag);
extern sceSdTransCallback sceSdSetTransCallback(u_short channel,
                                                sceSdTransCallback func);
extern sceSdIRQCallback sceSdSetIRQCallback(sceSdIRQCallback func);
extern int sceSdSetEffectAttr(int core, sceSdEffectAttr *attr);
extern void sceSdGetEffectAttr(int core, sceSdEffectAttr *attr);
extern int sceSdClearEffectWorkArea(int core, int channel, int effect_mode);
extern sceSdTransIntrHandler sceSdSetTransIntrHandler(int channel,
                                                      sceSdTransIntrHandler func,
                                                      void *arg);
extern sceSdSpu2IntrHandler sceSdSetSpu2IntrHandler(sceSdSpu2IntrHandler func,
                                                    void *arg);

#endif /* IOP_LIBSD_H */
