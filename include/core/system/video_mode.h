#ifndef CORE_SYSTEM_VIDEO_MODE_H
#define CORE_SYSTEM_VIDEO_MODE_H

#include "gt3/edition.h"

// Europe outputs PAL (50 Hz, 512 lines); Japan and North America output NTSC (60 Hz, 448 lines).
#if GT3_PAL_VIDEO
enum {
    VideoFrameRate = 50,
    VideoHeight = 512,
    VideoMode = 3,
    StartupFadeFrames = 12,
    StartupHoldFrames = 124,
    LoaderSplashHoldFrames = 100,
    LoaderSplashImageSize = 512 * 1024,
    HudNoticeFadeFrames = 20,
    HudIndicatorBlinkPhaseStep = 25
};
#define VIDEO_FRAME_SECONDS (1.0f / 50.0f)
#define VIDEO_VERTICAL_SCALE 1.1428571f
#define VIDEO_ASPECT_RATIO 1.0445713f
#define FLARE_ASPECT_RATIO 1.094f
#define FLARE_WIDE_ASPECT_RATIO 1.458f
#define HUD_WIDE_LEFT -106.47168f
#define HUD_WIDE_RIGHT 746.4717f
#define HUD_WIDE_SCALE 0.75054705f
#define HUD_WIDE_OFFSET 106.35568f
#define CAR_GET_FADE_STEP 0.06f
#define CAR_GET_SPIN_TARGET 0.42000002f
#define CAR_GET_SPIN_STEP 0.002f
#define CAR_GET_SPIN_FACTOR -0.25f
#else
enum {
    VideoFrameRate = 60,
    VideoHeight = 448,
    VideoMode = 2,
    StartupFadeFrames = 15,
    StartupHoldFrames = 150,
    LoaderSplashHoldFrames = 120,
    LoaderSplashImageSize = 256 * 1024,
    HudNoticeFadeFrames = 24,
    HudIndicatorBlinkPhaseStep = 21
};
#define VIDEO_FRAME_SECONDS (1.0f / 60.0f)
#define VIDEO_VERTICAL_SCALE 1.0f
#define VIDEO_ASPECT_RATIO 1.098f
#define FLARE_ASPECT_RATIO 0.911f
#define FLARE_WIDE_ASPECT_RATIO 1.214f
#define HUD_WIDE_LEFT -106.432495f
#define HUD_WIDE_RIGHT 746.4325f
#define HUD_WIDE_SCALE 0.7504553f
#define HUD_WIDE_OFFSET 106.40781f
#define CAR_GET_FADE_STEP 0.05f
#define CAR_GET_SPIN_TARGET 0.35f
#define CAR_GET_SPIN_STEP 0.0013888889f
#define CAR_GET_SPIN_FACTOR -0.20833333f
#endif

#endif
