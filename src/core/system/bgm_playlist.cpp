#include "core/system/music.h"
#include "core/garage/garage_records.h"

namespace pdistd {
int randInt();
float randFloat01(unsigned *seed);
}
extern "C" unsigned long carDatabaseKey(const char *name);

namespace gt2k_menu {
const gameAudio::MusicEntry *getMusicTrackInfo(const MusicTrackId *id, int *index) {
    gameAudio::TrackList list = gameAudio::trackList(20);
    for (unsigned i = 0; i < list.count; ++i) {
        if (id->id == carDatabaseKey(list.items[i].name)) {
            if (index) *index = i;
            return &list.items[i];
        }
    }
    if (index) *index = 0;
    return list.items;
}
}

struct BgmTrack {
    unsigned long id;
    signed char played, enabled;
    short order;

    void clear() {
        played = 0;
        enabled = 1;
        id = 0;
    }
    int place() const { return order; }
    void setPlace(int index) { order = index; }
};

struct BgmTrackEntry {
    int reserved;
    const char *name;
    int fields[3];
};

struct PlaylistEntry {
    unsigned long id;
    signed char played, enabled;
    short order;
    unsigned char reserved[4];
};

struct Playlist {
    unsigned count;
    unsigned short position;
    signed char shuffle, empty;
    unsigned char reserved[8];
    PlaylistEntry tracks[1];
};

struct ShuffleTrack {
    unsigned long id;
    signed char played, enabled;
    short order;
    unsigned char reserved[4];
};

struct ShuffleQueue {
    unsigned count;
    unsigned short position;
    signed char shuffle, empty;
    unsigned char reserved[8];
    ShuffleTrack tracks[1];
};

void shuffleTracks(BgmPlaylist *playlist);
void setPlaylistShuffle(unsigned int playlist, unsigned int enabled);

extern "C" void resetTrackFlags(Playlist *list);
extern "C" void restartPlaylist(Playlist *list);
extern "C" void orderTracks(Playlist *list);

// Fills the playlist with every race track and shuffles it.
void BgmPlaylist::reset() {
    BgmPlaylist *playlist = this;
    unsigned i;
    gameAudio::TrackList list = gameAudio::trackList(20);
    playlist->seed = pdistd::randInt();
    for (i = 0; i < 64; ++i)
        ((BgmTrack *)playlist->tracks)[i].clear();
    playlist->count = 0;
    for (i = 0; i < list.count; ++i) {
        BgmTrack *track = &((BgmTrack *)playlist->tracks)[playlist->count];
        track->id = carDatabaseKey(reinterpret_cast<BgmTrackEntry *>(list.items)[i].name);
        ++playlist->count;
    }
    setPlaylistShuffle((unsigned int)playlist, 1);
}

extern "C" void resetTrackFlags(Playlist *list) {
    int empty = 1;
    for (unsigned i = 0; i < list->count; ++i) {
        PlaylistEntry *track = &list->tracks[i];
        track->played = !track->enabled;
        if (!track->played) empty = 0;
    }
    list->empty = empty;
}

void setPlaylistShuffle(unsigned int param_0, unsigned int param_1) {
    *(unsigned char *)(unsigned char *)(param_0 + 6) = param_1;
    restartPlaylist((Playlist *)param_0);
    return;
}

extern "C" void restartPlaylist(Playlist *list) {
    if (!list->shuffle) orderTracks(list);
    else shuffleTracks((BgmPlaylist *)list);
}

extern "C" void orderTracks(Playlist *list) {
    resetTrackFlags(list);
    list->position = 0;
    for (unsigned i = 0; i < list->count; ++i)
        list->tracks[i].order = i;
}

// Deals every track a random place, probing onward from places already taken.
void shuffleTracks(BgmPlaylist *playlist) {
    unsigned i;
    resetTrackFlags((Playlist *)playlist);
    for (i = 0; i < playlist->count; ++i)
        ((BgmTrack *)playlist->tracks)[i].order = -1;
    unsigned seed = playlist->seed;
    playlist->position = 0;
    for (i = 0; i < playlist->count; ++i) {
        unsigned index = (unsigned)(pdistd::randFloat01(&seed) * playlist->count);
        for (unsigned probe = 0; probe < playlist->count; ++probe) {
            if (((BgmTrack *)playlist->tracks)[index].place() < 0)
                break;
            if (++index >= playlist->count)
                index = 0;
        }
        ((BgmTrack *)playlist->tracks)[index].setPlace(i);
    }
    playlist->seed = (int)(pdistd::randFloat01(&seed) * 32768.0f);
}

ShuffleTrack *takeNextTrack(ShuffleQueue *queue) {
    ShuffleTrack *found = 0;
    unsigned position = queue->position;
    do {
        if (queue->empty) return 0;
        for (unsigned i = 0; i < queue->count; ++i) {
            ShuffleTrack *track = &queue->tracks[i];
            if ((short)position == track->order) {
                ++position;
                if (!track->played) {
                    track->played = 1;
                    found = track;
                }
                if (position >= queue->count) {
                    restartPlaylist((Playlist *)queue);
                    position = 0;
                }
                break;
            }
        }
    } while (!found);
    queue->position = position;
    return found;
}
