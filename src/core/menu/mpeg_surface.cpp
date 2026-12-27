#include "core/graphics/pgl.h"
#include "core/menu/mpeg_surface.h"
#include "gt3/edition.h"
#include "core/menu/interrupt_lock.h"
#include "core/system/iop_load_module.h"
#include "core/system/pdi_mpeg_rpc.h"

extern "C" int setPageMode(int mode);
#if GT3_SHARED_MPEG_BUFFERS
int movieCommandBusy(mpegif *mpeg) __asm__("isEuMpegQueueFilled__Fv");
#endif

MpegSurface::MpegSurface() : m_surface(), m_mpeg(0) {
}

MpegSurface::~MpegSurface() {
    close();
}

void MpegSurface::open(int w, int h) {
    m_uploaded = 0;
    m_prevState = 0;
    m_state = 0;
    int prio[4];
    prio[0] = 1;
    prio[1] = 4;
    prio[2] = 10;
    prio[3] = 11;
    m_mpeg = new mpegif(prio, w, h);
    m_width = w;
    m_height = h;
    calcTextureSize(w, h);
    m_fieldMode = FieldMovie;
#if GT3_DUAL_MPEG_RPC
    m_frame = -1;
#endif
    m_paused = 0;
}

void MpegSurface::close() {
    m_prevState = 0;
    m_state = 0;
    if (m_mpeg) {
        int enabled = disableInterrupts();
        delete m_mpeg;
        m_mpeg = 0;
        if (enabled)
            EI();
    }
}

void MpegSurface::preload(const char *name) {
    if (m_mpeg) {
        m_mpeg->preload(name, 0x500000);
    }
}

void MpegSurface::freePreload() {
    if (m_mpeg) {
        m_mpeg->freePreload();
    }
}

void MpegSurface::calcTextureSize(int w, int h) {
    m_width = w;
    m_height = h;
    m_texWidth = 1;
    if (m_texWidth < m_width) {
        do {
            m_texWidth <<= 1;
            if (m_texWidth >= 1024) {
                break;
            }
        } while (m_texWidth < m_width);
    }
    float targetH = (m_fieldMode == FieldMovie) ? static_cast<float>(h / 2) : static_cast<float>(h);
    m_texHeight = 1;
    if (!(targetH <= static_cast<float>(m_texHeight))) {
        do {
            m_texHeight <<= 1;
            if (m_texHeight >= 1024) {
                break;
            }
        } while (!(targetH <= static_cast<float>(m_texHeight)));
    }
}

void MpegSurface::uploadHalfHeight() {
    if (!m_mpeg) {
        return;
    }
    m_surface.format = 0;
    m_surface.width = m_width;
    m_surface.height = m_height / 2;
    m_surface.allocate();
    m_uploaded = 1;
    const unsigned char *pixels = reinterpret_cast<const unsigned char *>(m_prevState);
    int yStart;
    int yEnd;
    if (pglGetField() != 3) {
        yStart = 0;
        yEnd = m_height / 2;
    } else {
        yStart = m_height / 2;
        yEnd = m_height;
    }
    for (int x = 0; x < m_width; x += 16) {
        for (int y = 0; y < m_height; y += 16) {
            if (y >= yStart && y < yEnd) {
                pglWritePixels(m_surface.base, m_surface.format, (m_surface.width + 63) & -64, x, y - yStart, 16, 16, pixels);
            }
            pixels += 1024;
        }
    }
    pglTexFlush();
    m_surface.bindTexture();
    pglTexParameter(2, 0);
    pglTexParameter(3, 0);
}

void MpegSurface::uploadFullHeight() {
    if (!m_mpeg) {
        return;
    }
    m_surface.format = 0;
    m_surface.width = m_width;
    m_surface.height = m_height;
    m_surface.allocate();
    m_uploaded = 1;
    const unsigned char *pixels = reinterpret_cast<const unsigned char *>(m_prevState);
    for (int y = 0; y < m_width; y += 16) {
        for (int x = 0; x < m_height; x += 16) {
            pglWritePixels(m_surface.base, m_surface.format, (m_surface.width + 63) & -64, y, x, 16, 16, pixels);
            pixels += 1024;
        }
    }
    pglTexFlush();
    m_surface.bindTexture();
    pglTexParameter(2, 1);
    pglTexParameter(3, 1);
}

void MpegSurface::upload() {
    if (m_fieldMode == FieldMovie) {
        uploadHalfHeight();
    } else {
        uploadFullHeight();
    }
}

void MpegSurface::releaseSurface() {
    if (m_mpeg) {
        m_surface.release();
        m_uploaded = 0;
    }
}

static inline int playbackPending(mpegif *mpeg) {
    return mpeg->sendCmd(4, 0) != 4;
}

void loadGtmodeRenderAssets(const char *arg) {
    MpegSurface *movie = reinterpret_cast<MpegSurface *>(const_cast<char *>(arg));
    if (!movie->m_mpeg || movie->m_paused)
        return;
    if (pglGetField() == 4) {
        if (movie->m_state)
            movie->m_mpeg->cmd2();
        movie->m_state = movie->m_mpeg->checkStatus();
#if GT3_DUAL_MPEG_RPC
        if (movie->m_state) {
            long long frame = movie->m_frame++;
            if (frame >= 0) {
#if GT3_PAL_VIDEO
                const int margin = 20000;
                long long start = frame * 40000;
                long long end = (frame + 1) * 40000;
#else
                const int margin = 16685;
                long long start = frame * 2000000000 / 59933;
                long long end = (frame + 1) * 2000000000 / 59933;
#endif
                if (start >= margin)
                    start -= margin;
                pdimpeg::sendAudio(start, end + margin);
            }
        } else if (movie->m_frame > 0 && playbackPending(movie->m_mpeg)) {
            pdimpeg::sendAudio(0, 0x7fffffffffffffffLL);
        }
#endif
    }
    if (movie->m_state)
        movie->m_prevState = movie->m_state;
}

struct MpegPlayView {
    unsigned char pad00[0x90];
    char name[0x80];
    int isMemory;
    int useAudioWait;
    int playMode;
};

int MpegSurface::play(const char *name, int useAudioWait, int playMode) {
    mpegif *mpeg = m_mpeg;
    if (!mpeg) {
        return 0;
    }
    MpegPlayView *view = reinterpret_cast<MpegPlayView *>(mpeg);
    int ret;
    if (view->isMemory && strcmp(name, view->name) == 0) {
        view->playMode = 1;
        ret = mpeg->control(0, 0, playMode, 1);
    } else {
        view->playMode = 0;
        ret = mpeg->control(name, useAudioWait, playMode, 1);
    }
    m_prevState = 0;
    m_state = 0;
    return ret;
}

int MpegSurface::playSimple(const char *name, int useAudioWait, int playMode) {
    if (!m_mpeg) {
        return 0;
    }
    *reinterpret_cast<int *>(reinterpret_cast<unsigned char *>(m_mpeg) + 0x118) = 0;
    int ret = m_mpeg->control(name, useAudioWait, playMode, 2);
    if (!ret) {
        m_prevState = 0;
        m_state = 0;
    }
    return ret;
}

// A looping page movie, played until its stream reports the end.
struct PageMovie {
    const char *name;
    int width;
    int height;
    MovieFieldMode fieldMode;
    bool waitAudio;
    bool repeat;
};

extern "C" void playPageMovie(MpegSurface *surface, const PageMovie *movie) {
#if GT3_DUAL_MPEG_RPC
    surface->m_frame = -1;
#endif
    int waitAudio;
    if (movie->waitAudio)
        waitAudio = 1;
    else
        waitAudio = 0;
    int repeat;
    if (movie->repeat)
        repeat = 1;
    else
        repeat = 0;
#if !GT3_DUAL_MPEG_RPC
    while (surface->play(movie->name, waitAudio, repeat))
        setPageMode(1);
    surface->m_fieldMode = movie->fieldMode;
    surface->calcTextureSize(movie->width, movie->height);
#else
    surface->m_fieldMode = movie->fieldMode;
    surface->calcTextureSize(movie->width, movie->height);
    while (surface->play(movie->name, waitAudio, repeat))
        setPageMode(1);
#endif
#if GT3_SHARED_MPEG_BUFFERS
    while (movieCommandBusy(surface->m_mpeg))
        setPageMode(1);
#endif
}

void MpegSurface::abort() {
    m_prevState = 0;
    m_state = 0;
    if (m_mpeg) {
        m_mpeg->abort();
    }
}

void MpegSurface::setPaused(int paused) {
    m_paused = paused;
    if (paused) {
        abort();
    }
}

static inline int moviePending(mpegif *mpeg) {
    return mpeg ? mpeg->sendCmd(4, 0) != 4 : 0;
}

static inline int requestStop(mpegif *mpeg) {
    return mpeg ? mpeg->sendCmd(3, 0) : 0;
}

static inline int movieActive(mpegif *mpeg) {
    if (!mpeg)
        return 0;
    int state = mpeg->sendCmd(4, 0);
    return state != 1 && state != 4;
}

void MpegSurface::stopMovie() {
#if GT3_DUAL_MPEG_RPC
    pdimpeg::sendAudio(0, 0x7fffffffffffffffLL);
#endif
    while (requestStop(m_mpeg))
        setPageMode(1);
    while (movieActive(m_mpeg))
        setPageMode(1);
    while (moviePending(m_mpeg))
        setPageMode(1);
}

namespace gt2k_menu {
MpegSurface g_mpegSurface;
}
