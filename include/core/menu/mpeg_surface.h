#ifndef GT3_CORE_MENU_MPEG_SURFACE_H
#define GT3_CORE_MENU_MPEG_SURFACE_H

#include "gt3/edition.h"

#include "core/graphics/surface.h"
#include "core/movie/mpegif.h"

// Whether a stream carries interlaced fields, each half the picture height.
enum MovieFieldMode { FrameMovie, FieldMovie };

class MpegSurface {
public:
    Surface m_surface;
    int m_uploaded;
    int m_state;
    int m_prevState;
    int m_width;
    int m_height;
    int m_texWidth;
    int m_texHeight;
    MovieFieldMode m_fieldMode;
#if GT3_DUAL_MPEG_RPC
    int m_frame;
#endif
    int m_paused;
    mpegif *m_mpeg;

    MpegSurface();
    ~MpegSurface();
    void open(int w, int h);
    void close();
    void preload(const char *name);
    void freePreload();
    void calcTextureSize(int w, int h);
    void uploadHalfHeight();
    void uploadFullHeight();
    void upload();
    void releaseSurface();
    int play(const char *name, int useAudioWait, int playMode);
    int playSimple(const char *name, int useAudioWait, int playMode);
    void abort();
    void setPaused(int paused);
    void stopMovie();
};

#endif
