#ifndef GT3_CORE_MENU_MOVIE_CONTROL_H
#define GT3_CORE_MENU_MOVIE_CONTROL_H

#include "gt3/edition.h"

#include "core/menu/control_base.h"
#define MPEG_IMAGE_INTERFACE
#include "core/menu/mpeg_image.h"
#include "core/menu/render_base.h"

#ifdef __GNUG__
#pragma interface
#endif

namespace gt2k_menu {

// Corner color unpacked from 0xAABBGGRR; the last shift leaves alpha alone, so it needs no mask.
struct MovieTint {
    float red, green, blue, alpha;

    MovieTint(unsigned int rgba) {
        red = (rgba & 0xff) / 255.0f;
        rgba >>= 8;
        green = (rgba & 0xff) / 255.0f;
        rgba >>= 8;
        blue = (rgba & 0xff) / 255.0f;
        rgba >>= 8;
        alpha = rgba / 255.0f;
    }
    MovieTint &operator=(const MovieTint &src) {
        red = src.red;
        green = src.green;
        blue = src.blue;
        alpha = src.alpha;
        return *this;
    }
};

#if !GT3_DUAL_MPEG_RPC
inline MpegImage::MpegImage(int param)
    : Item(0, 0), m_u(0.0f), m_v(0.0f), m_w(1.0f), m_h(1.0f), m_flags(0) {
    m_texture = reinterpret_cast<void *>(param);
}
#endif

// Shows the playing movie across the whole screen and fades it out at the end.
class MovieRender : public RenderBase {
    int m_fade;
    MpegImage m_image;

    static void setCorner(MpegImage *image, int corner, const MovieTint &tint) {
        *reinterpret_cast<MovieTint *>(image->m_colors[corner]) = tint;
    }
    static void fillScreen(MpegImage *image, unsigned int rgba) {
        image->m_posX.setPosition(320.0f);
        image->m_posY.setPosition(224.0f);
        image->m_scaleX = 640.0f;
        image->m_scaleY = 448.0f;
        setCorner(image, 0, MovieTint(rgba));
        setCorner(image, 1, MovieTint(rgba));
        setCorner(image, 2, MovieTint(rgba));
        setCorner(image, 3, MovieTint(rgba));
    }

public:
    MovieRender() : m_fade(-1), m_image(0) { fillScreen(&m_image, 0x80808080); }
    virtual void update();
    virtual void draw(Surface *context);

    void startFade(int frames) { m_fade = frames; }
    bool fading() const { return m_fade > 0; }
};

// Plays one movie from start to finish while it is constructed.
class MovieControl : public ControlBase {
    MovieRender m_render;

public:
    MovieControl(const void *movie);
};

} // namespace gt2k_menu

#endif
