#include <stddef.h>
#include "core/camera/battle_focus.h"
#include "core/camera/camera_director.h"
#include "core/camera/shot_bank.h"
#include "core/camera/shot_transition.h"
#include "core/race/camera_slots.h"
#include "core/menu/records_menu_arg.h"
#include "gt3/edition_manifest.h"
#include <new>
#include "core/system/unit_arena_64.h"
#include "core/race/race_camera_base.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"

struct DemoSession {
    unsigned char reserved[19008];
    int lastCategory, repeats;
};

struct DirectorOptions {
    char pad[0x2ff38];
    struct Settings {
        char prefix[84];
        int enabled;
        // Japan v1.01 keeps one more word ahead of the preset than the export builds.
        char reserved[GT3_CAMERA_OPTIONS_SIZE - 88];
        int preset;
        int modes[4];
    } settings;
};

struct ShotTransition;

struct ShotControls {
    unsigned char pad[0x9604];
    short active[4];
};

// Picks the attract-mode category and variant, forcing a change after four repeats.
void chooseDemo(int *category, int *variant, float random) {
    DemoSession *session = reinterpret_cast<DemoSession *>(reinterpret_cast<char *>(gt2k_game::getGameStatus()) + 0x307c8);
    int repeats = session->repeats + 1;
    if (random < 0.33f)
        *category = 0;
    else if (random < 0.66f)
        *category = 2;
    else
        *category = 1;
    if (repeats >= 4)
        *category = 1;
    switch (*category) {
    case 0:
        *category = 0;
        *variant = 0;
        break;
    case 2:
        *category = 2;
        switch ((int)(random * 100.0f) % 3) {
        case 0:
            *variant = 0;
            break;
        case 1:
            *variant = 1;
            break;
        default:
            *variant = 2;
            break;
        }
        break;
    default:
        *category = 1;
        *variant = 2;
        session->repeats = 0;
        break;
    }
    session->lastCategory = *category;
    ++session->repeats;
}

CameraSlot *cameraSlot(int index) {
    if (index >= 4)
        index = 0;
    return &cameraSlots[index];
}

CameraSlot *CameraSlotOwner::slot(int index) {
    if (index >= 4)
        index = 0;
    return &cameraSlots[index];
}

int nextCameraSlot(ShotBank *bank, int forward, int channel) {
    int mask = (signed char)cameraSlots[bank->ranges[channel].start()].flags;
    int slot = bank->ranges[channel].end();
    for (int i = 0; i < 3; ++i) {
        if (forward) {
            if (++slot >= 3) slot = 0;
        } else {
            if (--slot < 0) slot = 2;
        }
        if ((mask >> slot) & 1) return slot;
    }
    return bank->ranges[channel].end();
}

void setShotControls(void *data, int player, int view, int preset, int mode);

void loadShotControls(void *shot, int player, int view) {
    DirectorOptions::Settings *settings = &((DirectorOptions *)gt2k_game::getGameStatus())->settings;
    int preset = settings->preset;
    setShotControls(shot, player, view, preset, settings->modes[preset]);
}

void setShotControls(void *data, int player, int view, int preset, int mode) {
    ShotBank *bank = (ShotBank *)data;
    if (preset < 0) preset = 0;
    if (preset >= 4) preset = 0;
    if (mode < 0) mode = 0;
    if (mode >= 3) mode = 0;
    signed char *slot = (signed char *)&cameraSlots[preset];
    int valid = (slot[0] >> mode) & 1;
    if (!valid) mode = slot[2];
    int enabled = slot[1] != 0;
    ShotState *shot = &bank->channels[view].selection;
    bank->ranges[view].first = preset;
    bank->ranges[view].last = mode;
    ((ShotControls *)data)->active[view] = 1;
    switch (preset) {
    case 0: case 1: case 3:
        initializeShotView(shot, shot->first, 1);
        refreshShot((ShotTransition *)shot);
        resetShotTime((ShotTransition *)shot);
        break;
    }
    CameraBattleFocus *focus = (CameraBattleFocus *)bank->channels[view].battleFocus;
    focus->reset((RaceBattleContext *)player, shot->first, mode);
    ((CameraDirectorState *)data)->reset();
    DirectorOptions::Settings *settings = &((DirectorOptions *)gt2k_game::getGameStatus())->settings;
    char *selected = (char *)settings + preset * sizeof(int);
    settings->preset = preset;
    *(int *)(selected + offsetof(DirectorOptions::Settings, modes)) = mode;
    if (enabled) settings->enabled = 1;
}

CameraSlot cameraSlots[4] __attribute__((aligned(8))) = {
    { 0x00000001 },
    { 0x00020104 },
    { 0x00020007 },
    { 0x00000001 },
};
