#ifndef IOP_INTRMAN_H
#define IOP_INTRMAN_H

#define INUM_SPU         9
#define INUM_DMA_4       36
#define INUM_DMA_7       40

#define IOP_IRQ_SPU      9
#define IOP_IRQ_SIO2     17
#define IOP_IRQ_USB      22
#define IOP_IRQ_ILINK    24
#define IOP_IRQ_DMA_SPU  36
#define IOP_IRQ_DMA_SPU2 40

#define HTYPE_ASM        0
#define HTYPE_C          1
#define HTYPE_FULL       2

extern int RegisterIntrHandler(int irq, int mode, int (*handler)(void *), void *arg);
extern int ReleaseIntrHandler(int irq);
extern int EnableIntr(int irq);
extern int DisableIntr(int irq, int *res);
extern int CpuDisableIntr();
extern int CpuEnableIntr();
extern int CpuSuspendIntr(int *oldstat);
extern int CpuResumeIntr(int oldstat);
extern int QueryIntrContext(void);

#endif /* IOP_INTRMAN_H */
