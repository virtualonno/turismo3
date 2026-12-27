#ifndef CORE_SYSTEM_MUSIC_H
#define CORE_SYSTEM_MUSIC_H

#include "core/menu/music_track.h"

#include "core/system/database_io.h"

/* The moments of a race track that the replay cameras wait for, 32 kinds of them. */
struct MusicCues {
    MusicCues *base;
    int rate;                   // time units per second
    unsigned length;            // of the track
    int counts[32];
    unsigned *times[32];
};

void relocateMusicCues(unsigned cues);

struct RelocRecord5 : gameAudio::MusicEntry {
    void relocate(int delta, int hasCues);
};

struct RelocRecordList {
    RelocRecord5 *items;
    unsigned int count;

    void relocate(int delta, int hasCues);
};

namespace pdispu2 { struct InstrumentBank; struct SequenceFile; }

namespace gameAudio {
struct TrackList {
    MusicEntry *items;
    unsigned count;
    TrackList() {}
    TrackList(MusicEntry *p, unsigned n) : items(p), count(n) {}
    TrackList(const TrackList &other) : items(other.items), count(other.count) {}
};

struct BankTracks {
    unsigned header[2], base, count;
    RelocRecordList lists[17];
};

struct MusicBank {
    unsigned header[2], base, count;
    unsigned trackCount;
    RelocRecordList lists[1];
};

struct StreamGroup {
    const char *name;
    TrackList *list;
};

extern BankTracks *musicBank;
extern MusicBank *streamBank;
extern pdispu2::InstrumentBank *streamBuffer;
extern pdispu2::SequenceFile *streamWork;
extern StreamGroup streamGroups[];
extern int streamSemaphore, streamPlaying;
extern int musicSemaphore, previousTrack;
extern unsigned trackIndex;
int trackGroup(int);
void selectTrack(int, int, float, int);
void relocateMusic(MusicBank *bank);
TrackList musicTracks(int group);
TrackList streamTracks(int group);
TrackList trackList(int index);
void stopMusic();
void setMusicVolume(float volume);
void setStreamVolume(float volume);
}

#endif
