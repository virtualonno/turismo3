#ifndef CORE_GARAGE_GARAGE_RECORDS_H
#define CORE_GARAGE_GARAGE_RECORDS_H

#include "core/garage/game_options.h"
#include "core/menu/music_track.h"
#include "gt3/edition_manifest.h"

struct GarageRecordTail {
    char data[592];
    const char *load(const void *source);
    char *write(void *dest) const;
};

/* The options as saved: the same bytes as GarageStatusCopy, its controller grid last. */
struct GarageRecordBlock {
    enum { SettingsBytes = 1592 }; // all that precedes the grid
    gt2k_game::GameOptions options;
    char settings[SettingsBytes - sizeof(gt2k_game::GameOptions)];
    GarageRecordTail tail;
    static int packedSize();
    static void restoreSelection();
    static void captureSelection();
    const char *load(const void *source);
    char *write(void *dest);
};

/* The race music as the player arranged it, and how far it has been played. */
struct BgmPlaylist {
    unsigned int count;
    unsigned short position; /* whose turn is next */
    signed char shuffle;
    signed char empty;       /* no track is enabled */
    unsigned short seed;     /* of the next shuffle */
    gt2k_menu::MusicTrackId tracks[64];

    void reset();
};

/* Controller assignments by page and row. */
struct StatusGrid {
    int entries[4][2][10];
    int settings[20];
    int axes[2][2][8];
    int reserved[16];

    StatusGrid &copy(const StatusGrid &source);
    StatusGrid();
    void reset();
    void resetRow(int page, int row);
    void resetAxes(int page, int row);
    int firstCode(int page, int row, int column) const;
    int secondCode(int page, int row, int column) const;
    int thirdCode(int page, int row, int column) const;

    void set(int page, int row, int column, int value);
    int get(int page, int row, int column) const;
};

struct GarageStatusCopy {
    int options[25];
#if GT3_SCREEN_POSITION_ADJUST
    int screenOffsetX;
    int screenOffsetY;
#endif
    unsigned char clearedOptions[GT3_SELECT_EDITION(108, 112, 100)];
    int clearedTail;
    int cameraModes[16];
    float volume;
    int audioFlags[3];
    unsigned char clearedTable[256];
#if GT3_GARAGE_RANDOM_STREAM
    int extraState;
#endif
    BgmPlaylist playlist;
    StatusGrid grid;
    GarageStatusCopy();
    void reset();
};

#endif
