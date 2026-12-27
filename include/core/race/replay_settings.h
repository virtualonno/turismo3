#ifndef CORE_RACE_REPLAY_SETTINGS_H
#define CORE_RACE_REPLAY_SETTINGS_H

#include "core/menu/records_menu_arg.h"
#include "gt3/edition.h"
#include "gt3/edition_manifest.h"

/* The Japanese release saves one more word before the camera choice and never
   locks the display items in split screen. */
#define REPLAY_CAMERA_OFFSET GT3_CAMERA_OPTIONS_SIZE
#define REPLAY_HAS_SPLIT_DISPLAY_LOCK GT3_REVISED_HUD_EVENTS

/* The replay choices saved with the sound settings. */
struct ReplaySettings {
    gt2k_game::SoundConfig sound;
    unsigned char reserved[REPLAY_CAMERA_OFFSET - sizeof(gt2k_game::SoundConfig)];
    int cameraMode;
    int cameraTarget[4];
};

#endif
