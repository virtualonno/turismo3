#include "cdvd_internal.h"

int sceCdPowerOff(int *stat)
{
    int ret;

    if (!_sceCd_scmd_prechk(33))
        return 0;
    if (sceSifCallRpc(&_sceCd_cd_scmd, 33, 0, 0, 0, _sceCd_scmdrdata, 8, 0, 0) < 0) {
        SignalSema(_sceCd_scmd_semid);
        return 0;
    }
    *stat = *(int *)CDVD_UNCACHED(&_sceCd_scmdrdata[1]);
    ret = *(int *)CDVD_UNCACHED(_sceCd_scmdrdata);
    SignalSema(_sceCd_scmd_semid);
    return ret;
}
