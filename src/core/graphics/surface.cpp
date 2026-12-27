#include "core/graphics/surface.h"
#include "core/graphics/pgl.h"
#include "core/graphics/pgl_state.h"
#include "core/graphics/vram.h"

Surface::Surface()
{
    base = -1;
    fieldMode = 0;
    state = 0;
    displayEnabled = 0;
    ownsMemory = 0;
    hasViewport = 0;
    doubleHeight = 0;
}

Surface::~Surface()
{
    if (ownsMemory)
        gGraphicsMemory.release(base);
}

Surface::Surface(int format, int width, int height)
{
    fieldMode = 0;
    state = 0;
    hasViewport = 0;
    doubleHeight = 0;
    this->format = format;
    this->width = width;
    this->height = height;
    allocate();
}

Surface::Surface(const Surface &other, int format)
{
    operator=(other);
    this->format = format;
    displayEnabled = 0;
    allocate();
}

Surface &Surface::operator=(const Surface &other)
{
    int sourceBase = other.base;
    int sourceDisplayEnabled = other.displayEnabled;
    base = sourceBase;
    displayEnabled = sourceDisplayEnabled;
    format = other.format;
    ownsMemory = 0;
    int sourceHasViewport = other.hasViewport;
    int sourceWidth = other.width;
    hasViewport = sourceHasViewport;
    width = sourceWidth;
    int sourceDoubleHeight = other.doubleHeight;
    int sourceHeight = other.height;
    doubleHeight = sourceDoubleHeight;
    height = sourceHeight;
    x = other.x;
    y = other.y;
    viewportWidth = other.viewportWidth;
    viewportHeight = other.viewportHeight;
    fieldMode = other.fieldMode;
    state = other.state;
    return *this;
}

Surface &Surface::copyFrom(Surface *source, int magFilter, int minFilter)
{
    pglPushAttrib(PGL_TARGET_BITS);
    source->bindTexture();
    bindDraw();
    pglField(PGL_FULL_FRAME);
    pglTexParameter(PGL_MAG_FILTER, magFilter);
    pglTexParameter(PGL_MIN_FILTER, minFilter);
    pglDisable(PGL_ALPHA_TEST);
    pglDisable(PGL_BLEND);
    pglDisable(PGL_DEPTH_TEST);
    pglColor4f(1.0f, 1.0f, 1.0f, 1.0f);
    pglTexRect(0.0f, 0.0f, width, height, 0.0f, 0.0f, source->width, source->height);
    pglPopAttrib();
    return *this;
}

void Surface::deflickerFrom(Surface *source, int singlePass, float weight)
{
    pglPushAttrib(PGL_TARGET_BITS);
    int srcWidth = source->width;
    int srcHeight = source->height;
    int dstWidth = width;
    int dstHeight = height;
    if (hasViewport) {
        dstWidth = viewportWidth;
        dstHeight = doubleHeight ? viewportHeight >> 1 : viewportHeight;
    }
    float dx = 0.0f;
    float dy = 1.0f - weight;
    source->bindTexture();
    bindDraw();
    pglField(PGL_FULL_FRAME);
    pglDrawMode(PGL_MASK_NONE);
    pglDisable(PGL_DESTINATION_ALPHA_TEST);
    pglDisable(PGL_ALPHA_TEST);
    pglDisable(PGL_FOG);
    pglDepthMask(0);
    pglColor(0x80ffffff);
    pglTexParameter(PGL_MAG_FILTER, PGL_LINEAR);
    pglTexParameter(PGL_MIN_FILTER, PGL_LINEAR);
    pglTexEnv(PGL_MODULATE);
    if (pglGetField() == PGL_UPPER_FIELD) {
        pglDisable(PGL_BLEND);
        pglTexRect(dx, 0.0f, dstWidth + dx, dstHeight, 0.0f, dy, srcWidth, srcHeight + dy);
        pglAlphaFunc(PGL_BLEND_FIXED, 0.5f);
        pglEnable(PGL_BLEND);
        pglTexRect(-dx, 0.0f, dstWidth - dx, dstHeight, 0.0f, -dy, srcWidth, srcHeight - dy);
    } else if (singlePass) {
        pglDisable(PGL_BLEND);
        pglTexRect(0.0f, 0.0f, dstWidth, dstHeight, 0.0f, 0.5f, srcWidth, srcHeight + 0.5f);
    } else {
        pglDisable(PGL_BLEND);
        pglTexRect(dx, 0.0f, dstWidth + dx, dstHeight, 0.0f, 1.0f - dy, srcWidth, srcHeight + 1.0f - dy);
        pglAlphaFunc(PGL_BLEND_FIXED, 0.5f);
        pglEnable(PGL_BLEND);
        pglTexRect(-dx, 0.0f, dstWidth - dx, dstHeight, 0.0f, dy + 1.0f, srcWidth, srcHeight + 1.0f + dy);
    }
    pglPopAttrib();
}

void Surface::setBase(int address)
{
    base = address;
    ownsMemory = 0;
}

void Surface::setFieldMode(int mode)
{
    fieldMode = mode;
    if (mode == PGL_FULL_FRAME || mode == PGL_SHIFTED_FRAME)
        doubleHeight = 0;
    else
        doubleHeight = 1;
}

void Surface::setViewport(int x, int y, int width, int height)
{
    hasViewport = 1;
    this->y = y;
    viewportWidth = width;
    viewportHeight = height;
    this->x = x;
}

int Surface::getSize() const
{
    return pglImageSize(format, width, height, 0);
}

int Surface::getDisplayHeight() const
{
    if (hasViewport)
        return viewportHeight;
    return doubleHeight ? height * 2 : height;
}

void Surface::bindRead() const
{
    pglReadBuffer(base, format, width, height);
}

void Surface::bindDraw() const
{
    pglDrawBuffer(base, format, width, height);
    pglField(fieldMode);
    pglDrawMode(state);
    if (hasViewport)
        pglScissor(x, y, viewportWidth, viewportHeight);
}

void Surface::bindDepth() const
{
    pglDepthBuffer(base, format);
}

void Surface::bindTexture() const
{
    __pglFlushVertices();
    pglTexFlush();
    pglTexImage(0, base, format, (width + 63) & ~63);
    pglTexSize(width, height);
    pglTexRegion(PGL_AXIS_U, 0, width - PglTexture::clampAdjustment);
    pglTexRegion(PGL_AXIS_V, 0, height - PglTexture::clampAdjustment);
    pglTexParameter(PGL_WRAP_U, PGL_CLAMP);
    pglTexParameter(PGL_WRAP_V, PGL_CLAMP);
    pglTexParameter(PGL_TEXTURE_FUNCTION, PGL_MODULATE);
    pglTexParameter(PGL_MAX_LEVEL, 0);
}

void Surface::getTexture(PglTexture *texture) const
{
    pglTextureInit(texture);
    pglTextureImage(texture, 0, base, format, (width + 63) & ~63);
    pglTextureSize(texture, width, height);
    pglTextureRegion(texture, PGL_AXIS_U, 0, width - PglTexture::clampAdjustment);
    pglTextureRegion(texture, PGL_AXIS_V, 0, height - PglTexture::clampAdjustment);
    pglTextureParameter(texture, PGL_WRAP_U, PGL_CLAMP);
    pglTextureParameter(texture, PGL_WRAP_V, PGL_CLAMP);
}

void Surface::bindDisplay() const
{
    if (displayEnabled) {
        if (hasViewport)
            pglDisplayRect(x, y, viewportWidth, viewportHeight);
        else
            pglDisplayRect(0, 0, width, height);
        pglDisplayBuffer(base, format, width, height);
    } else {
        pglDisplayEnable(0);
    }
}

void Surface::captureDrawBuffer()
{
    if (ownsMemory)
        gGraphicsMemory.release(base);
    ownsMemory = 0;
    pglGetDrawBuffer(&base, &format, &width, &height);
    fieldMode = pglGetField();
    state = pglGetDrawState();
    pglGetScissor(&x, &y, &viewportWidth, &viewportHeight);
    hasViewport = 1;
}

int Surface::allocate()
{
    return allocate(getSize());
}

int Surface::allocate(int size)
{
    base = gGraphicsMemory.allocate(size);
    ownsMemory = 1;
    displayEnabled = 0;
    return base;
}

void Surface::release()
{
    if (ownsMemory)
        gGraphicsMemory.release(base);
    base = -1;
    ownsMemory = 0;
}

void Surface::readPixels(void *pixels, int format) const
{
    gVramPool.flush();
    pglReadPixels(base, format, width, 0, 0, width, height, pixels);
}

void Surface::writePixels(const void *pixels, int format) const
{
    int mode = pglPath(PGL_IMAGE_PATH);
    pglWritePixels(base, format, width, 0, 0, width, height, pixels);
    pglFence(PGL_FENCE_SIGNAL);
    pglPath(PGL_LIST_PATH);
    pglFence(PGL_FENCE_WAIT);
    pglPath(mode);
}

void Surface::loadTextures(TexTable *table)
{
    if (base >= 0)
        gVramPool.release(base);
    base = gVramPool.allocate(table->blocks << 6, 0);
    ownsMemory = 1;
    pgluRemapTextures(table, base);
    int mode = pglPath(PGL_IMAGE_PATH);
    pgluLoadTextures(table);
    pglFence(PGL_FENCE_SIGNAL);
    pglPath(PGL_LIST_PATH);
    pglFence(PGL_FENCE_WAIT);
    pglPath(mode);
    pglTexFlush();
}
