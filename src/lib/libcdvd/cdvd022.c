#include <string.h>
#include "cdvd_internal.h"

int _sceCdRM(char *m, u_int *stat)
{
    int ret;

    if (!_sceCd_scmd_prechk(5))
        return 0;
    if (sceSifCallRpc(&_sceCd_cd_scmd, 26, 0, 0, 0, _sceCd_scmdrdata, 24, 0, 0) < 0) {
        SignalSema(_sceCd_scmd_semid);
        return 0;
    }
    memcpy(m, CDVD_UNCACHED(&_sceCd_scmdrdata[2]), 16);
    *stat = *(u_int *)CDVD_UNCACHED(&_sceCd_scmdrdata[1]);
    ret = *(int *)CDVD_UNCACHED(_sceCd_scmdrdata);
    SignalSema(_sceCd_scmd_semid);
    return ret;
}
