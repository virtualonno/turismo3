/* Clean-room PlayStation 2 libgraph: sceGsResetGraph. */
#include <eekernel.h>
#include <eeregs.h>
#include <libgraph.h>

enum GsResetMode {
    GsResetAll = 0,
    GsResetDrawing = 1,
    GsResetCrt = 5,
};

__attribute__((section(".text.sceGsResetGraph")))
void sceGsResetGraph(short mode, short inter, short omode, short ffmode)
{
    sceGsGParam *param;

    switch (mode) {
    case GsResetAll:
        param = sceGsGetGParam();
        *GS_CSR = 0x200UL;
        param->sceGsInterMode = inter;
        param->sceGsOutMode = omode;
        param->sceGsVersion = (u_short)((*GS_CSR >> 16) & 0xff);
        GsPutIMR(0xff00);
        param->sceGsFFMode = (ffmode != 0);
        if (param->sceGsVSCfunc) {
            DisableIntc(2);
            RemoveIntcHandler(2, param->sceGsVSCid);
            param->sceGsVSCfunc = 0;
            param->sceGsVSCid = 0;
        }
        SetGsCrt(inter & 1, omode & 0xff, ffmode & 1);
        break;
    case GsResetDrawing:
        *GS_CSR = 0x100UL;
        break;
    case GsResetCrt:
        param = sceGsGetGParam();
        param->sceGsFFMode = (ffmode != 0);
        param->sceGsInterMode = inter;
        param->sceGsOutMode = omode;
        param->sceGsVersion = (u_short)((*GS_CSR >> 16) & 0xff);
        SetGsCrt(inter & 1, omode & 0xff, ffmode & 1);
        break;
    default:
        break;
    }
}
