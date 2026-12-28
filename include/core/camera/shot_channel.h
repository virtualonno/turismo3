#ifndef CORE_CAMERA_SHOT_CHANNEL_H
#define CORE_CAMERA_SHOT_CHANNEL_H

#include "core/camera/camera_battle_watcher.h"
#include "core/race/slot_flags.h"

// The part of a channel that precedes its shot selection.
struct ShotChannelHeader {
    SlotFlags flags;
    char flagsTail[12];
    CameraBattleWatcher watcher;
};

// Buttons that step a channel between cars and views.
enum { PreviousCar = 0x100000, NextCar = 0x200000, ChangeView = 0x400000 };

#endif
