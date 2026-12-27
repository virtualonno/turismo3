/* Clean-room PlayStation 2 EE performance counter interface. */
#ifndef _PS2SDK_LIBPC_H
#define _PS2SDK_LIBPC_H

/* Performance counter control register (PCCR) fields. */
#define SCE_PC_CTE      (1U << 31)
#define SCE_PC0_EXL     (1U << 1)
#define SCE_PC0_K       (1U << 2)
#define SCE_PC0_S       (1U << 3)
#define SCE_PC0_U       (1U << 4)
#define SCE_PC1_EXL     (1U << 11)
#define SCE_PC1_K       (1U << 12)
#define SCE_PC1_S       (1U << 13)
#define SCE_PC1_U       (1U << 14)

/* Stop the counters, load them and count the events that control selects. */
static __inline__ void scePcStart(int control, int counter0, int counter1)
{
    __asm__ __volatile__("mtps $0, 0\n\t"
                         "sync.p\n\t"
                         "mtpc %z1, 0\n\t"
                         "mtpc %z2, 1\n\t"
                         "mtps %0, 0\n\t"
                         "sync.p"
                         : : "r"(control), "rJ"(counter0), "rJ"(counter1));
}

static __inline__ void scePcStop(void)
{
    __asm__ __volatile__("mtps $0, 0\n\t"
                         "sync.p");
}

#endif
