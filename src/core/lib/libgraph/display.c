#include <eekernel.h>
#include <eeregs.h>
#include <libgraph.h>

char graphLibraryTag[16] = "PsIIlibgraph2221";
sceGsGParam g_sce_gs_gparam = { SCE_GS_INTERLACE, SCE_GS_NTSC, SCE_GS_FRAME, 3, 0, 0 };

__attribute__((section(".text.sceGsGetGParam")))
sceGsGParam *sceGsGetGParam(void) {
    return &g_sce_gs_gparam;
}

enum GsResetMode {
    GsResetAll = 0,
    GsResetDrawing = 1,
    GsResetCrt = 5,
};

__attribute__((section(".text.sceGsResetGraph")))
void setDisplayCrt(short mode, short inter, short omode, short ffmode)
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
