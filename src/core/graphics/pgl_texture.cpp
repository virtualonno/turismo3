#include "core/graphics/pgl.h"
#include "core/graphics/pgl_state.h"

void pglTextureInit(PglTexture *texture)
{
    texture->tex0 = 1UL << 34;
    texture->tex1 = 0x60;
    texture->miptbp2 = 0;
    texture->clamp = 0;
    texture->miptbp1 = 0;
}

void pglTextureImage(PglTexture *texture, int level, unsigned int base, int format, int stride)
{
    base >>= 6;
    stride >>= 6;
    switch (level) {
    case 0:
        texture->image.TBP0 = base;
        texture->image.TBW = stride;
        texture->image.PSM = format;
        texture->image.TCC = 1;
        break;
    case 1:
        texture->lowLevels.firstBase = base;
        texture->lowLevels.firstWidth = stride;
        break;
    case 2:
        texture->lowLevels.secondBase = base;
        texture->lowLevels.secondWidth = stride;
        break;
    case 3:
        texture->lowLevels.thirdBase = base;
        texture->lowLevels.thirdWidth = stride;
        break;
    case 4:
        texture->highLevels.firstBase = base;
        texture->highLevels.firstWidth = stride;
        break;
    case 5:
        texture->highLevels.secondBase = base;
        texture->highLevels.secondWidth = stride;
        break;
    case 6:
        texture->highLevels.thirdBase = base;
        texture->highLevels.thirdWidth = stride;
        break;
    }
}

void pglTextureSize(PglTexture *texture, int width, int height)
{
    int tw = 1;
    while (tw < 10 && (1 << tw) < width)
        ++tw;
    int th = 1;
    while (th < 10 && (1 << th) < height)
        ++th;
    texture->image.TW = tw;
    texture->image.TH = th;
}

void pglTextureParameter(PglTexture *texture, int parameter, int value)
{
    switch (parameter) {
    case PGL_TEXTURE_ALPHA: texture->image.TCC = value; break;
    case PGL_TEXTURE_FUNCTION: texture->image.TFX = value; break;
    case PGL_MIN_FILTER: texture->filter.MMIN = value; break;
    case PGL_MAG_FILTER: texture->filter.MMAG = value; break;
    case PGL_WRAP_U: texture->region.WMS = value; break;
    case PGL_WRAP_V: texture->region.WMT = value; break;
    case PGL_LOD_METHOD: texture->filter.LCM = value; break;
    case PGL_MAX_LEVEL: texture->filter.MXL = value; break;
    case PGL_LOD_BIAS: texture->filter.K = value; break;
    case PGL_LOD_SHIFT: texture->filter.L = value; break;
    }
}

void pglTextureRegion(PglTexture *texture, int axis, int min, int max)
{
    switch (axis) {
    case PGL_AXIS_U:
        texture->region.MINU = min;
        texture->region.MAXU = max;
        break;
    case PGL_AXIS_V:
        texture->region.MINV = min;
        texture->region.MAXV = max;
        break;
    }
}

/* Returns the size in bytes of an image whose sides are rounded up to whole GS
   pages, or -1 for a format it does not know. The rounded width is its stride. */
int pglImageSize(int format, int width, int height, int *stride) {
    int pageWidth, pageHeight, shift;
    switch (format) {
    case SCE_GS_PSMCT32:
    case SCE_GS_PSMCT24:
    case GS_PSMT8H:
    case GS_PSMT4HL:
    case GS_PSMT4HH:
    case SCE_GS_PSMZ32:
    case SCE_GS_PSMZ24:
        pageWidth = 64;
        pageHeight = 32;
        shift = 11;
        break;
    case SCE_GS_PSMCT16:
    case SCE_GS_PSMCT16S:
    case SCE_GS_PSMZ16:
    case SCE_GS_PSMZ16S:
        pageWidth = 64;
        pageHeight = 64;
        shift = 12;
        break;
    case GS_PSMT8:
        pageWidth = 128;
        pageHeight = 64;
        shift = 13;
        break;
    case GS_PSMT4:
        pageWidth = 128;
        pageHeight = 128;
        shift = 14;
        break;
    default:
        return -1;
    }
    int columns = (width + pageWidth - 1) & -pageWidth;
    int rows = (height + pageHeight - 1) & -pageHeight;
    if (stride) *stride = columns;
    return (columns * rows << 11) >> shift;
}
