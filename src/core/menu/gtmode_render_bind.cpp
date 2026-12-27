#include "core/menu/ipic_control.h"

class MpegSurface;
void loadGtmodeRenderAssets(const char *path);

namespace gt2k_menu {

extern MpegSurface g_mpegSurface;

void ArcadeRender::draw(RenderContext *context) {
    loadGtmodeRenderAssets(reinterpret_cast<const char *>(&g_mpegSurface));
    RenderBase::draw(context);
}

} // namespace gt2k_menu
