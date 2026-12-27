#ifndef CORE_HUD_DISPLAY_OPTIONS_H
#define CORE_HUD_DISPLAY_OPTIONS_H

namespace gt2k_game {
struct GameStatusRecordsView;
GameStatusRecordsView *getGameStatus();
}

int findRaceLayout(void *database, const char *name);

// The display items of the replay menu, which the player switches one by one.
enum DisplayOptionMask {
    ShowMeters = 0x01,
    ShowMessages = 0x02,
    ShowTimes = 0x04,
    ShowMap = 0x08,
    ShowSteering = 0x10,
    ShowTires = 0x20,
    ShowPedals = 0x40,
    ShowEverything = -1
};

struct DisplayOptions {
    int settings[19];
    // The items shown in a race that the player only watches, a DisplayOptionMask.
    int displayItems;
    bool keepRaceLayout;
};

// Where the game status keeps the player's options.
enum { gameStatusOptionsOffset = 0x2ff38 };

static inline const DisplayOptions *displayOptions() {
    unsigned char *status = reinterpret_cast<unsigned char *>(gt2k_game::getGameStatus());
    return reinterpret_cast<const DisplayOptions *>(status + gameStatusOptionsOffset);
}

static inline bool keepRaceLayoutOption() {
    return displayOptions()->keepRaceLayout;
}

// The normal and widescreen forms of the layout for two players on one screen.
enum { SplitScreenLayout = 7, WideSplitScreenLayout = 8 };

static inline bool hasWideVariant(int layout) {
    return layout == SplitScreenLayout || layout == WideSplitScreenLayout;
}

#endif
