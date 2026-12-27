/* Clean-room PlayStation 2 SIF DMA & register ABI header. */
#ifndef _PS2SDK_SIF_H
#define _PS2SDK_SIF_H

#include <eetypes.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SIF_MSCOM  0x1
#define SIF_SMCOM  0x2
#define SIF_MSFLG  0x3
#define SIF_SMFLG  0x4

#define SIF_DMA_INT   0x02
#define SIF_DMA_INT_I 0x02
#define SIF_DMA_INT_O 0x04
#define SIF_DMA_SPR   0x08
#define SIF_DMA_BSN   0x10
#define SIF_DMA_TAG   0x20
#define SIF_DMA_ERT   0x40

typedef struct {
    u_int data;
    u_int addr;
    u_int size;
    u_int mode;
} sceSifDmaData;

u_int sceSifSetDma(sceSifDmaData *sdd, int len);
u_int isceSifSetDma(sceSifDmaData *sdd, int len);
int sceSifDmaStat(u_int id);
int isceSifDmaStat(u_int id);
void sceSifSetDChain(void);
int isceSifSetDChain(void);
int sceSifSetReg(u_int reg, u_int val);
u_int sceSifGetReg(u_int reg);
void sceSifStopDma(void);
void sceSifWriteBackDCache(void *addr, int size);

#ifdef __cplusplus
}
#endif

#endif /* _PS2SDK_SIF_H */
