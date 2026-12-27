#include "cdvd_internal.h"

int sceCdReadClock(sceCdCLOCK *rtc)
{
    int ret;

    if (!_sceCd_scmd_prechk(15))
        return 0;
    if (SCE_CD_debug > 0)
        scePrintf("Libcdvd call Clock read 1\n");
    if (sceSifCallRpc(&_sceCd_cd_scmd, 1, 0, 0, 0, _sceCd_scmdrdata, 16, 0, 0) < 0) {
        SignalSema(_sceCd_scmd_semid);
        return 0;
    }
    *rtc = *(sceCdCLOCK *)CDVD_UNCACHED(&_sceCd_scmdrdata[1]);
    if (SCE_CD_debug > 0)
        scePrintf("Libcdvd call Clock read 2\n");
    ret = *(int *)CDVD_UNCACHED(_sceCd_scmdrdata);
    SignalSema(_sceCd_scmd_semid);
    return ret;
}
