#include <libgraph.h>

char graphLibraryTag[16] = "PsIIlibgraph2221";
sceGsGParam g_sce_gs_gparam = { SCE_GS_INTERLACE, SCE_GS_NTSC, SCE_GS_FRAME, 3, 0, 0 };

__attribute__((section(".text.sceGsGetGParam")))
sceGsGParam *sceGsGetGParam(void) {
    return &g_sce_gs_gparam;
}