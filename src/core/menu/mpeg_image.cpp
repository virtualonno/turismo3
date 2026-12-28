#include "gt3/compiler.h"
#include "core/menu/anchored_quad.h"
#include "gt3/edition.h"
#include "core/menu/mpeg_image_ops.h"
#include "core/graphics/pgl.h"
#include "core/graphics/surface.h"
#include "core/menu/ipic.h"
#include "core/menu/object.h"
#include "core/system/heap_operations.h"
#include "core/menu/operator_base.h"
#include "core/menu/operator_list.h"
#include "core/menu/mpeg_image.h"

extern void *currentMenuHeapAddress();
extern "C" void *allocateHudVertices(int count);
extern "C" void submitHudStrip(float *vertices, void *normals, void *colors, void *texCoords, int count);

class MpegSurface {
public:
    unsigned char surfaceHeader[0x08];
    int width;
    int height;
    unsigned char surfaceState[0x30];
    int active;
    unsigned char activeTail[0x08];
    int texW;
    int texH;

    void upload();
    void releaseSurface();
};

namespace gt2k_menu {

extern void buildItemQuadVerts(void *item, float *verts, float x, float y, float w, float h);
extern "C" void packDrawableColors(void *item, void *verts);
extern "C" void drawMenuImage(void *item);
extern "C" void onDraw__Q29gt2k_menu8Drawable();
extern MpegSurface g_mpegSurface;
extern "C" void onUpdate__Q29gt2k_menu4Item(void *item);

struct IpicView {
    unsigned char header[0x08];
    int size;
    int width;
    int height;
};

#if GT3_DUAL_MPEG_RPC
MpegImage::MpegImage(int param)
    : Item(0, 0), m_u(0.0f), m_v(0.0f), m_w(1.0f), m_h(1.0f), m_flags(0)
{
    initMpegImageBuffer(this);
    *reinterpret_cast<int *>(reinterpret_cast<unsigned char *>(this) + 0xcc) = param;
}
#endif

MpegImage::MpegImage(const void *data, const void *arg)
    : Item(data, arg), m_u(0.0f), m_v(0.0f), m_w(1.0f), m_h(1.0f), m_flags(0)
{
    initMpegImageBuffer(this);
}

#if GT3_DUAL_MPEG_RPC
MpegImage::~MpegImage() {
    void *buf = m_imageBuffer;
    if (buf) {
        m_imageBuffer = 0;
        pdistdAllocatorFree(currentMenuHeapAddress(), buf);
    }
}
#endif

// The Japanese release has no picture archive, so the item shows only its movie there.

#if GT3_DUAL_MPEG_RPC
void MpegImageOps::setIpic(Ipic *ipic) {
    void *old = m_imageBuffer;
    if (old) {
        m_imageBuffer = 0;
        pdistdAllocatorFree(currentMenuHeapAddress(), old);
    }
    if (!ipic) {
        m_imageBuffer = 0;
        return;
    }
    IpicView *view = reinterpret_cast<IpicView *>(ipic);
    void *buf = pdistdAllocatorAllocate(currentMenuHeapAddress(), view->size, 64);
    ipic->decode(buf);
    m_imageBuffer = buf;
    m_width = view->width;
    m_height = view->height;
}
#endif

void MpegImageOps::buildMpegUv(float *out) const {
    float sx = (float)((g_mpegSurface.width + 63) & -64) / (float)g_mpegSurface.texW;
    float sy = (float)g_mpegSurface.height / (float)g_mpegSurface.texH;
    out[0] = sx * m_u;
    out[1] = sy * m_v;
    out[2] = sx * (m_u + m_w);
    out[3] = sy * m_v;
    out[4] = sx * m_u;
    out[5] = sy * (m_v + m_h);
    out[6] = sx * (m_u + m_w);
    out[7] = sy * (m_v + m_h);
}

#if GT3_DUAL_MPEG_RPC
void MpegImageOps::buildPow2Uv(float *out, int w, int h) const {
    int pw = 1;
    while (pw <= 1024 && pw < w) {
        pw <<= 1;
    }
    float sx = (float)w / (float)pw;
    int ph = 1;
    while (ph <= 1024 && ph < h) {
        ph <<= 1;
    }
    float sy = (float)h / (float)ph;
    out[0] = sx * m_u;
    out[1] = sy * m_v;
    out[2] = sx * (m_u + m_w);
    out[3] = sy * m_v;
    out[4] = sx * m_u;
    out[5] = sy * (m_v + m_h);
    out[6] = sx * (m_u + m_w);
    out[7] = sy * (m_v + m_h);
}
#endif

void MpegImage::onUpdate() {
    onUpdate__Q29gt2k_menu4Item(this);
}

#if GT3_DUAL_MPEG_RPC
void MpegImageOps::drawIpic() {
    Surface s;
    s.width = m_width;
    s.height = m_height;
    s.format = 0;
    s.allocate();
    const unsigned char *pixels = reinterpret_cast<const unsigned char *>(m_imageBuffer);
    for (int y = 0; y < m_height; y += 16) {
        for (int x = 0; x < m_width; x += 16) {
            int fmt = s.format;
            int base = s.base;
            pglWritePixels(base, fmt, (s.width + 63) & -64, x, y, 16, 16, pixels);
            pixels += 1024;
        }
    }
    pglTexFlush();
    s.bindTexture();
    pglTexParameter(2, 1);
    pglTexParameter(3, 1);
    void *col = allocateHudVertices(1);
    packDrawableColors(this, col);
    void *pos = allocateHudVertices(3);
    buildAnchoredQuad(this, pos, m_posX, m_posY, m_scaleX, m_scaleY);
    void *uv = allocateHudVertices(2);
    buildPow2Uv(reinterpret_cast<float *>(uv), m_width, m_height);
    submitHudStrip(reinterpret_cast<float *>(pos), 0, col, uv, 4);
    s.release();
}
#endif

void MpegImageOps::onDraw() {
    if (!*reinterpret_cast<int *>(reinterpret_cast<unsigned char *>(this) + 0xac)) {
        return;
    }
    if (g_mpegSurface.active) {
        onDraw__Q29gt2k_menu8Drawable();
        g_mpegSurface.upload();
        void *col = allocateHudVertices(1);
        packDrawableColors(this, col);
        void *pos = allocateHudVertices(3);
        if (m_flags) {
            buildItemQuadVerts(this, reinterpret_cast<float *>(pos), m_posX, m_posY, m_scaleX, m_scaleY);
        } else {
            buildAnchoredQuad(this, pos, m_posX, m_posY, m_scaleX, m_scaleY);
        }
        void *uv = allocateHudVertices(2);
        buildMpegUv(reinterpret_cast<float *>(uv));
        submitHudStrip(reinterpret_cast<float *>(pos), 0, col, uv, 4);
        g_mpegSurface.releaseSurface();
    } else {
        // JP has no IPIC still-image path.
#if GT3_DUAL_MPEG_RPC
        if (m_imageBuffer) {
            drawIpic();
            return;
        }
#endif
        if (*reinterpret_cast<int *>(reinterpret_cast<unsigned char *>(this) + 0xcc)) {
            drawMenuImage(this);
        }
    }
}

} // namespace gt2k_menu

void setMenuRecordWord272(unsigned int param_0, unsigned int param_1) {
    *(unsigned int *)(unsigned char *)((unsigned int)param_0 + 272) = param_1;
    return;
}

namespace gt2k_menu {

void MpegImageOps::setUv(float u, float v, float w, float h) {
    m_u = u;
    m_v = v;
    m_w = w;
    m_h = h;
}

#if !GT3_DUAL_MPEG_RPC
MpegImage::MpegImage(int param)
    : Item(0, 0), m_u(0.0f), m_v(0.0f), m_w(1.0f), m_h(1.0f), m_flags(0)
{
    initMpegImageBuffer(this);
    *reinterpret_cast<int *>(reinterpret_cast<unsigned char *>(this) + 0xcc) = param;
}
#endif

} // namespace gt2k_menu
