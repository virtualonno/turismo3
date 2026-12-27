#include <eekernel.h>

#define STATUS_EIE 0x10000

int DIntr(void)
{
    int eie, enabled;

    __asm__ __volatile__("mfc0 %0, $12" : "=r"(eie));
    eie &= STATUS_EIE;
    if (eie) {
        enabled = eie != 0;
        /* Repeat DI until the synchronized Status read shows EIE clear. */
        __asm__ __volatile__(
            ".p2align 3\n"
            "0:\n\t"
            "di\n\t"
            "sync.p\n\t"
            "mfc0 $2, $12\n\t"
            "lui $3, 0x1\n\t"
            "and $2, $2, $3\n\t"
            "bne $2, $0, 0b"
            : : : "$2", "$3");
    } else {
        enabled = 0;
    }
    return enabled;
}

int EIntr(void)
{
    int eie;

    __asm__ __volatile__("mfc0 %0, $12" : "=r"(eie));
    eie &= STATUS_EIE;
    __asm__ __volatile__("ei");
    return eie != 0;
}
