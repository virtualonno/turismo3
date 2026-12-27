#include "core/system/sound_instrument.h"
#include "core/system/music.h"
#include "core/system/audio_rpc.h"
#include "core/system/pdistd_heap.h"
#include <stdlib.h>
#include <string.h>

void relocateMusicCues(unsigned int address) {
    MusicCues *cues = (MusicCues *)address;
    int delta = (char *)cues - (char *)cues->base;
    cues->base = cues;
    for (int i = 0; i < 32; ++i)
        cues->times[i] = (unsigned *)((char *)cues->times[i] + delta);
}

namespace gameAudio {

BankTracks *musicBank = 0;

void fixupMusicBank(void *data) {
    BankTracks *bank = (BankTracks *)data;
    long delta = (long)bank - bank->base;
    bank->base = (unsigned)bank;
    for (unsigned i = 0; i < 17; ++i) {
        bank->lists[i].relocate(delta, 1);
        for (unsigned j = 0; j < bank->lists[i].count; ++j)
            relocateMusicCues((unsigned)bank->lists[i].items[j].cues);
    }
}

void loadMusicBank() {
    if (!musicBank) {
        void *bank = readDatabaseFile("bgm/ads.inf", 0, 0, 1, &databaseIoContext);
        fixupMusicBank(bank);
        musicBank = (BankTracks *)bank;
    }
}

void releaseMusicBank() {
    if (musicBank) {
        void *bank = musicBank;
        musicBank = 0;
        pdistd::free(bank);
    }
}

TrackList musicTracks(int group) {
    if (group == -1) return TrackList(musicBank->lists[0].items, musicBank->count);
    return ((TrackList *)musicBank->lists)[group];
}

void setMusicVolume(float volume) {
    pdibgm::setVolume(volume);
}

void startBankTrack(int group, int track, float volume, int mode) {
    stopMusic();
    TrackList list = musicTracks(group);
    if (!list.count) return;
    int intro = 0;
    if (track == -1) track = rand() % list.count;
    if (track & 0x1000) {
        intro = 1;
        track &= ~0x1000;
    }
    MusicEntry *entry = &list.items[track % list.count];
    char path[112], name[112];
    unsigned sector, size;
    strcpy(name, "bgm/");
    if (intro) strcat(name, "i_");
    strcat(name, entry->name);
    if (readDatabaseFileAt(name, path, (int *)&sector, (int *)&size, &databaseIoContext) == -1) {
        setVoiceLevel((void *)4, 1.0f, 64, -1);
        return;
    }
    setMusicVolume(volume);
    pdibgm::play(sector, ((unsigned long)size + 2047) >> 11, mode, 0x40000, path);
}

void stopMusic() {
    pdibgm::stop();
}

}
