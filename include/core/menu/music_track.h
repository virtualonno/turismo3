#ifndef GT3_CORE_MENU_MUSIC_TRACK_H
#define GT3_CORE_MENU_MUSIC_TRACK_H

struct MusicCues;

namespace gameAudio {

struct MusicEntry {
    const char *group;          // the menu or occasion it plays on
    const char *name, *title, *artist;
    union {
        int sequence;           // of a menu tune, in music/music.seq
        MusicCues *cues;        // of a race track
    };
};

} // namespace gameAudio

namespace gt2k_menu {

struct MusicTrackId {
    unsigned long id;
    signed char mode;
    signed char playing;
    unsigned char reserved[6];
};

const gameAudio::MusicEntry *getMusicTrackInfo(const MusicTrackId *id, int *index);

} // namespace gt2k_menu

#endif
