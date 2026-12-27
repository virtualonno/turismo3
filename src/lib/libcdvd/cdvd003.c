#include "cdvd_internal.h"

u_int sceCdGetReadPos(void)
{
    if (sceCdCbfunc_num == SCECdFuncRead)
        return *(u_int *)CDVD_UNCACHED(&_sceCd_Read_cur_pos);
    return 0;
}
