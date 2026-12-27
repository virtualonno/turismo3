#include "ee_hw.h"
#include "core/system/clock_words.h"
#include "core/system/audio_rpc.h"
#include "core/system/music.h"
#include "core/system/sound_instrument.h"
#include "core/system/pdistd_heap.h"
#include "core/system/mixer.h"
#include "core/system/video_mode.h"
#include <eekernel.h>
#include <stdlib.h>
#include <string.h>

namespace pdispu2 {
void updateMixerIfActive();
void stopMixer();
void updateVoices();
}

struct AudioWorker { int thread, semaphore; };
typedef void (*StreamEntry)();
extern "C" int startWorkerThread(AudioWorker *, StreamEntry, void *, int, void *, int);
extern "C" void exitWorkerThread(AudioWorker *);
extern "C" void joinWorkerThread(AudioWorker *);
extern "C" void applyStreamVolume(unsigned short);

namespace gameAudio {

int streamSemaphore = -1;
MusicBank *streamBank = 0;
pdispu2::InstrumentBank *streamBuffer = 0;
int streamPlaying = 0;
pdispu2::SequenceFile *streamWork __attribute__((section(".sbss")));
pdispu2::Sequence streamSequence __attribute__((section(".bss")));

StreamGroup streamGroups[] = {
    { "arcade01", 0 },    { "battle2p01", 0 }, { "dealer01", 0 },
    { "free01", 0 },      { "gorace01", 0 },   { "gtmenu01", 0 },
    { "home01", 0 },      { "license01", 0 },  { "license02", 0 },
    { "machtest01", 0 },  { "main01", 0 },     { "mini01", 0 },
    { "option01", 0 },    { "theater01", 0 },  { "timetrial01", 0 },
    { "tune01", 0 },      { "wash01", 0 },     { "wheelshop01", 0 }
};

volatile int streamFinished = 0;
int streamHandler = -1;
int streamTickSema = -1;
AudioWorker streamWorker __attribute__((section(".sbss")));
unsigned char streamStack[4096] __attribute__((aligned(16), section(".bss")));

void releaseStreamBuffer();

void relocateMusic(MusicBank *bank) {
    long delta = (long)bank - bank->base;
    bank->base = (unsigned)bank;
    for (unsigned i = 0; i < bank->count; ++i) bank->lists[i].relocate(delta, 0);
}

void haltStream() {
    if (streamPlaying) {
        streamSequence.stop();
        streamPlaying = 0;
    }
}

int streamTick(int) {
    pdistdSignalSema(streamTickSema);
    ee_sync_l();
    ee_ei();
    return 1;
}

void streamLoop() {
    while (!streamFinished) {
        WaitSema(streamTickSema);
        pdispu2::updateVoices();
        pdispu2::updateMixerIfActive();
        pdibgm::pollStatus();
        gameClock::update();
    }
    exitWorkerThread(&streamWorker);
}

void initializeStream() {
    if (streamBank) return;
    streamSemaphore = pdistdCreateSema(1);
    streamPlaying = 0;
    MusicBank *bank = (MusicBank *)readDatabaseFile("music/music.inf", 0, 0, 1, &databaseIoContext);
    relocateMusic(bank);
    streamBank = bank;
    for (unsigned i = 0; i < bank->count; ++i) {
        const char *name = bank->lists[i].items[0].group;
        for (int j = 0; j < 18; ++j) {
            if (!strcmp(name, streamGroups[j].name)) {
                streamGroups[j].list = (TrackList *)&bank->lists[i];
                break;
            }
        }
    }
    const int rate = VideoFrameRate;
    pdispu2::startMixer();
    pdispu2::setMixerRate(rate);
    pdispu2::initSequencer();
    pdispu2::setSequenceRate(rate);
    pdispu2::setMixerReverb(4, 4095, 4095);
    pdispu2::setReverbVolume(4095, 4095);
    pdispu2::enableReverb(1);
    streamFinished = 0;
    streamTickSema = pdistdCreateSema(0);
    startWorkerThread(&streamWorker, streamLoop, 0, 6, streamStack, sizeof(streamStack));
    streamHandler = AddIntcHandler(3, streamTick, -1);
    EnableIntc(3);
}

void shutdownStream() {
    if (streamBank) {
        pdispu2::stopMixer();
        releaseStreamBuffer();
        pdistd::free(streamBank);
        DisableIntc(3);
        RemoveIntcHandler(3, streamHandler);
        int tick = streamTickSema;
        streamTickSema = -1;
        DeleteSema(tick);
        joinWorkerThread(&streamWorker);
        int sema = streamSemaphore;
        streamSemaphore = -1;
        DeleteSema(sema);
        streamBank = 0;
    }
}

TrackList streamTracks(int group) {
    if (group == -1) return TrackList(streamBank->lists[0].items, streamBank->trackCount);
    TrackList *list = streamGroups[group].list;
    if (!list) return TrackList(0, 0);
    return *list;
}

void setStreamVolume(float volume) {
    int level = (int)(volume * 16384.0f);
    if (level > 16383)
        level = 16383;
    applyStreamVolume(level);
}

void loadStreamBuffer() {
    WaitSema(streamSemaphore);
    if (!streamBuffer) {
        streamBuffer = (pdispu2::InstrumentBank *)pdistd::malloc(16384);
        setNextInstrumentBuffer((unsigned)streamBuffer, 16384);
        GTSOUNDINSTRUMENT instrument;
        GTSOUNDINSTRUMENT::exchangeAddress(0xac000);
        loadInstrumentFile(&instrument, "music/music.ins", 0);
        streamWork = (pdispu2::SequenceFile *)readDatabaseFile("music/music.seq", 0, 0, 1, &databaseIoContext);
        streamWork->relocate();
    }
    pdistdSignalSema(streamSemaphore);
}

void releaseStreamBuffer() {
    WaitSema(streamSemaphore);
    haltStream();
    if (streamBuffer) {
        pdistd::free(streamWork);
        pdistd::free(streamBuffer);
        streamBuffer = 0;
    }
    pdistdSignalSema(streamSemaphore);
}

void startStreamTrack(int group, int track, float volume, int mode) {
    WaitSema(streamSemaphore);
    haltStream();
    if (streamBuffer) {
        TrackList list = streamTracks(group);
        if (track == -1) track = rand() % list.count;
        track = list.items[track % list.count].sequence;
        setStreamVolume(volume);
        streamSequence.load(&streamWork->sequences[track], streamBuffer);
        streamSequence.restart();
        streamPlaying = 1;
    }
    pdistdSignalSema(streamSemaphore);
}

void stopStream() {
    WaitSema(streamSemaphore);
    haltStream();
    pdistdSignalSema(streamSemaphore);
}

}
