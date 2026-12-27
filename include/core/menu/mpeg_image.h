#ifndef GT3_CORE_MENU_MPEG_IMAGE_H
#define GT3_CORE_MENU_MPEG_IMAGE_H

#include "gt3/edition.h"

#include "core/menu/object.h"

// Units that only use the class leave its tables to the unit that defines it.
#if defined(__GNUG__) && defined(MPEG_IMAGE_INTERFACE)
#pragma interface
#endif

namespace gt2k_menu {

class MpegImage : public Item {
public:
    float m_u;
    float m_v;
    float m_w;
    float m_h;
    int m_flags;
#if GT3_DUAL_MPEG_RPC
    void *m_imageBuffer;
    int m_extra0;
    int m_extra1;
#endif

    MpegImage(int param);
    MpegImage(const void *data, const void *arg);
#if GT3_DUAL_MPEG_RPC
    virtual ~MpegImage();
#endif
    virtual void onUpdate() __asm__("onUpdate__Q29gt2k_menu12MpegImageOps");
    virtual void onDraw() __asm__("onDraw__Q29gt2k_menu12MpegImageOps");
};

static inline void initMpegImageBuffer(MpegImage *image) {
#if GT3_DUAL_MPEG_RPC
    image->m_imageBuffer = 0;
#else
    (void)image;
#endif
}

} // namespace gt2k_menu

#endif
