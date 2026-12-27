/* PlayStation 2 EE kernel library (libkernl:intr). */
#include <eekernel.h>

#define INTR_SAVE_AND_DISABLE(enabled)                  \
    do {                                                \
        __asm__ __volatile__("mfc0 %0, $12" : "=r"(enabled)); \
        enabled &= 0x10000;                             \
        if (enabled) {                                  \
            DI();                                       \
        }                                               \
    } while (0)

#define INTR_RESTORE(enabled)                           \
    __asm__ __volatile__("sync");                       \
    if (enabled) {                                      \
        EI();                                           \
    }

int DisableIntc(int cause)
{
    u_int enabled;
    int result;
    INTR_SAVE_AND_DISABLE(enabled);
    result = _DisableIntc(cause);
    INTR_RESTORE(enabled);
    return result;
}

int EnableIntc(int cause)
{
    u_int enabled;
    int result;
    INTR_SAVE_AND_DISABLE(enabled);
    result = _EnableIntc(cause);
    INTR_RESTORE(enabled);
    return result;
}

int DisableDmac(int channel)
{
    u_int enabled;
    int result;
    INTR_SAVE_AND_DISABLE(enabled);
    result = _DisableDmac(channel);
    INTR_RESTORE(enabled);
    return result;
}

int EnableDmac(int channel)
{
    u_int enabled;
    int result;
    INTR_SAVE_AND_DISABLE(enabled);
    result = _EnableDmac(channel);
    INTR_RESTORE(enabled);
    return result;
}

int iEnableIntc(int cause)
{
    int result = _iEnableIntc(cause);
    EE_SYNC_L();
    return result;
}

int iDisableIntc(int cause)
{
    int result = _iDisableIntc(cause);
    EE_SYNC_L();
    return result;
}

int iEnableDmac(int channel)
{
    int result = _iEnableDmac(channel);
    EE_SYNC_L();
    return result;
}

int iDisableDmac(int channel)
{
    int result = _iDisableDmac(channel);
    EE_SYNC_L();
    return result;
}
