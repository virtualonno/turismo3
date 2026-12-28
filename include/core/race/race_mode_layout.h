#ifndef CORE_RACE_RACE_MODE_LAYOUT_H
#define CORE_RACE_RACE_MODE_LAYOUT_H

#include "core/system/virtual_slot.h"
#include "gt3/edition_manifest.h"

// Every race mode embeds the race display after the 0xc8c0-byte basic mode.
// The Japanese display has smaller meter textures, so each later member moves.
enum {
    displayedModeSize = GT3_DISPLAYED_MODE_SIZE,
    licensePauseOffset = GT3_LICENSE_PAUSE_OFFSET,
    licenseModeSize = GT3_LICENSE_MODE_SIZE
};

enum {
    singlePlayerModeSize = displayedModeSize + 0x180,
    // The first member after the single-player mode's 0xe1dc bytes of race information.
    arcadeResultOffset = singlePlayerModeSize + 0xe1dc,
    arcadePauseOffset = arcadeResultOffset + 0x94c,
    arcadeReplayOffset = arcadePauseOffset + 0x2ac,
    arcadeModeSize = singlePlayerModeSize + 0x1d6c0,
    practicePauseOffset = singlePlayerModeSize + 0xe1dc,
    practiceReplayOffset = practicePauseOffset + 0x2ac,
    practiceModeSize = singlePlayerModeSize + 0x1cd80
};

struct ModeDispatchHeader {
    const VirtualSlot *dispatch;
};

struct ResultBaseDispatchHeader {
    unsigned char header[8];
    const int *dispatch;
};

#endif
