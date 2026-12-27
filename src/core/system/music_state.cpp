#include "core/system/music.h"
#include "core/system/audio_rpc.h"
#include <string.h>

namespace gameAudio {

int musicSource = 0;
int musicSemaphore = -1;
float musicVolume = 1.0f;
unsigned trackIndex = -1;
int previousTrack = -1;
float musicGain = 1.0f;

void loadMusicBank();
void releaseMusicBank();
void initializeStream();
void shutdownStream();
void stopStream();
void startStreamTrack(int track, int previous, float volume, int mode);
void startBankTrack(int track, int previous, float volume, int mode);
void stopCurrentTrack();
void stopPlayback();

int trackGroup(int index) {
    if (index < 18)
        return 0;
    if (index <= 34)
        return 1;
    return 2;
}

void selectTrack(int track, int previous, float gain, int mode) {
    float volume = gain * musicVolume;
    stopCurrentTrack();
    switch (trackGroup(track)) {
    case 0:
        musicSource = 2;
        startStreamTrack(track, previous, volume, mode);
        break;
    case 1:
        musicSource = 1;
        startBankTrack(track - 18, previous, volume, mode);
        break;
    }
    trackIndex = track;
    previousTrack = previous;
    musicGain = gain;
}

void stopCurrentTrack() {
    switch (musicSource) {
    case 1:
        stopMusic();
        break;
    case 2:
        stopStream();
        break;
    }
    previousTrack = -1;
    trackIndex = -1;
    musicSource = 0;
}

void initializeMusic() {
    musicSemaphore = pdistdCreateSema(1);
    loadMusicBank();
    initializeStream();
}

void shutdownMusic() {
    stopPlayback();
    shutdownStream();
    releaseMusicBank();
    DeleteSema(musicSemaphore);
    musicSemaphore = -1;
}

TrackList trackList(int index) {
    switch (trackGroup(index)) {
    case 0: return streamTracks(index);
    case 1: return musicTracks(index - 18);
    }
    return TrackList(0, 0);
}

float getMusicVolume() {
    return musicVolume;
}

float changeMusicVolume(float volume) {
    WaitSema(musicSemaphore);
    float previous = musicVolume;
    musicVolume = volume;
    volume *= musicGain;
    switch (musicSource) {
    case 1:
        setMusicVolume(volume);
        break;
    case 2:
        setStreamVolume(volume);
        break;
    }
    pdistdSignalSema(musicSemaphore);
    return previous;
}

}

extern "C" void playMusicTrack(int group, int track, int mode, float gain) {
    using namespace gameAudio;
    bool change = false;
    WaitSema(musicSemaphore);
    if (track != previousTrack) change = true;
    else if (track == -1 || (track & 0x1000) || trackGroup(group) != trackGroup(trackIndex)) {
        change = true;
    } else {
        TrackList oldList = trackList(trackIndex);
        TrackList newList = trackList(group);
        switch (trackGroup(group)) {
        case 1:
            change = strcmp(oldList.items[previousTrack].name, newList.items[track].name) != 0;
            break;
        case 0:
            change = oldList.items[previousTrack].sequence != newList.items[previousTrack].sequence;
            break;
        }
    }
    if (change) selectTrack(group, track, gain, mode);
    pdistdSignalSema(musicSemaphore);
}

namespace gameAudio {

void playTrack(int track, int previous, float gain, int mode) {
    WaitSema(musicSemaphore);
    selectTrack(track, previous, gain, mode);
    pdistdSignalSema(musicSemaphore);
}

void stopPlayback() {
    WaitSema(musicSemaphore);
    stopCurrentTrack();
    pdistdSignalSema(musicSemaphore);
}

}
