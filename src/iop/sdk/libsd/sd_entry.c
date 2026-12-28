#include "iop/intrman.h"
#include "iop/loadcore.h"
#include "sdk/libsd/sd_internal.h"

MODULE_ID("Sound_Device_Library", 0x0104);

int start(void)
{
    int oldstat;
    int ret;

    CpuSuspendIntr(&oldstat);
    ret = RegisterLibraryEntries(&_exp_libsd);
    CpuResumeIntr(oldstat);
    if (ret != 0)
        return NO_RESIDENT_END;

    _sd_init_dma_regs();
    return RESIDENT_END;
}
