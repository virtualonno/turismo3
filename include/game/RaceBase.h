#ifndef INCLUDE_GAME_RACEBASE_H
#define INCLUDE_GAME_RACEBASE_H

#include "common/types.h"
#include "game/fwd.h"

#ifdef __cplusplus
#include "core/race/game_object.h"

struct CameraDirectorStorage;
struct Control;
struct GhostEntry;

// How a race ended, as the code that ran it reads from finished.
enum { RACE_ENDED_EXIT = 2, RACE_ENDED_TIMEOUT = 3, RACE_ENDED_RETRY = 4, RACE_ENDED_INPUT = 5 };

// A music event carries a track to play or one of these.
enum { RACE_MUSIC_STOP = -1, RACE_MUSIC_PAUSE = -2, RACE_MUSIC_RESUME = -3 };

void initializeCameraDirector(CameraDirectorStorage *) __asm__("__19CameraDirectorSetup");
void releaseCameraDirector(CameraDirectorStorage *, int);

struct CameraDirectorStorage {
    unsigned char shots[624];
    int seeked;
    unsigned char transitions[10112 - 628];
    // Stands in for the driver's controls while it is set.
    Control *input;
    unsigned char state[0x9740 - 10116];
    CameraDirectorStorage() { initializeCameraDirector(this); }
    ~CameraDirectorStorage() { releaseCameraDirector(this, 0); }
};

// Memory a race lends to the menus shown over it.
struct RaceMenuMemory {
    unsigned char state[48];
    void *data;
    int size;
};

// A replay slot saves or loads the race as driven; a ghost slot does the same for the best
// lap. Slots whose meaning no caller settles hold their places by number.
struct RaceBase : GameObject {
    void *organization;
    void *dynamics;
    RaceBGMBase *bgm;
    unsigned char state[64 - 16];
    CameraDirectorStorage camera;
    int thread, mode, audioMode, active, paused, finished;
    // Set from outside the race thread and taken with interrupts off.
    volatile int frameSignal, restartSignal;
    unsigned char reserved[32];
    RaceBase();
#ifdef GT3_EMIT_RACE_PS2_BASE_RTTI
    virtual void destroySlot(int flags);
#else
    virtual ~RaceBase();
#endif
    virtual void update();
    void *operator new(unsigned int size);
    void operator delete(void *ptr, unsigned int size);
    static void destroy(RaceBase *race, int freeMemory);
    virtual RaceMenuMemory *menuMemory();
#ifdef GT3_EMIT_RACE_PS2_BASE_RTTI
    virtual int v06() __asm__("raceBaseDefaultQuery");
    virtual CameraDirectorStorage *cameras();
    virtual void fillReplayHeader(void *header) __asm__("fillReplayHeader__12RecordedRaceP12ReplayHeader");
    virtual void begin(int playback);
    virtual void prepareGhosts();
    virtual int replaySize();
    virtual void saveReplay(void *replay) __asm__("saveRaceBaseReplay__FPvT0");
    virtual void describeReplay(void *summary) __asm__("fillRaceReplaySummary");
    virtual void loadReplay(void *replay);
    virtual void saveReplayInput(void *replay);
    virtual int replayInputSize();
    virtual int ghostSize();
    virtual void saveGhost(void *replay) __asm__("saveRaceBaseGhostReplay__FPvT0");
    virtual void describeGhost(void *summary) __asm__("fillTrialReplaySummary");
    virtual void loadGhostCar(void *replay);
    virtual void loadGhostInput(void *replay);
    virtual void saveGhostInput(void *replay);
    virtual int ghostInputSize() __asm__("raceBaseQuery22__FPC8RaceBase");
    virtual void keepRecord();
    virtual const char *className() const;
    virtual Control *playerControl();
    virtual GhostEntry *getEntry(int id) __asm__("getDefaultRaceInput");
    virtual int pollEvents();
    virtual void advance(float seconds);
    virtual void updateFrame();
    virtual void handlePause();
    virtual void endFrame();
    virtual void postFinishEvents() __asm__("postRaceFinishEvents__FPv");
    virtual void requestStop();
    virtual void stop(int result);
    virtual void finish();
    virtual void startSound();
    virtual void pauseSound();
    virtual int waitFrame() __asm__("waitRaceFrame__FPv");
    virtual void fitTires();
    virtual void v41() __asm__("racePlayerEntryLeafFlag__FUi");
#else
    virtual int v06();
    virtual CameraDirectorStorage *cameras();
    virtual void fillReplayHeader(void *header);
    virtual void begin(int playback);
    virtual void prepareGhosts();
    virtual int replaySize();
    virtual void saveReplay(void *replay);
    virtual void describeReplay(void *summary);
    virtual void loadReplay(void *replay);
    virtual void saveReplayInput(void *replay);
    virtual int replayInputSize();
    virtual int ghostSize();
    virtual void saveGhost(void *replay);
    virtual void describeGhost(void *summary);
    virtual void loadGhostCar(void *replay);
    virtual void loadGhostInput(void *replay);
    virtual void saveGhostInput(void *replay);
    virtual int ghostInputSize();
    virtual void keepRecord();
    virtual const char *className() const;
    virtual Control *playerControl();
    virtual GhostEntry *getEntry(int id);
    // Handles the frame's race events; zero skips the rest of the frame.
    virtual int pollEvents();
    virtual void advance(float seconds);
    virtual void updateFrame();
    virtual void handlePause();
    virtual void endFrame();
    virtual void postFinishEvents();
    virtual void requestStop();
    virtual void stop(int result);
    virtual void finish();
    virtual void startSound();
    virtual void pauseSound();
    virtual int waitFrame();
    virtual void fitTires();
    virtual void v41();
#endif

    void setAudioMode(int value);
    void end();
    void setRestartSignal(int value);
    int takeFrameSignal();
};

#else
struct RaceBase {
    struct RaceBase_vtbl *vt;
};
#endif

#endif /* INCLUDE_GAME_RACEBASE_H */
