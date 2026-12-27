#ifndef CORE_MENU_ENDING_MOVIE_H
#define CORE_MENU_ENDING_MOVIE_H

#include "core/system/video_mode.h"

namespace gt2k_menu {

// An ending as the movie player reads it: the whole screen, with picture and sound.
struct EndingMovie {
    const char *path;
    int width, height, opening, video, audio;

    explicit EndingMovie(const char *file)
        : path(file), width(640), height(VideoHeight), opening(0), video(1), audio(1) {}
};

void playMenuMovie(const void *movie);

} // namespace gt2k_menu

#endif
