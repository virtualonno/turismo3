#ifndef INCLUDE_GAME_RACEPS2BASE_H
#define INCLUDE_GAME_RACEPS2BASE_H

#include "common/types.h"
#include "game/fwd.h"

#ifdef __cplusplus
#include "core/graphics/surface.h"
#include "core/race/depth_of_field.h"
#include "core/race/engine_voices.h"
#include "core/race/particle_pool.h"
#include "core/race/race_input.h"
#include "game/ErrorEventView.h"
#include "game/RaceBase.h"
#include "gt3/edition.h"

struct SceneEmitter;
class Surface;

struct FlareManagerStorage;
struct ParticleManagerStorage;
struct RigidBodyStorage;
struct RaceMusicStorage;
void initializeFlares(FlareManagerStorage *) __asm__("__12FlareStorage");
void releaseFlares(FlareManagerStorage *, int) __asm__("destroyFlare__FP10FlareClassi");
void initializeParticles(ParticleManagerStorage *) __asm__("constructParticlePool__FP17ParticleImagePool");
void releaseParticles(ParticleManagerStorage *, int) __asm__("destroyParticlePool__FP12ParticlePooli");
void initializeBodies(RigidBodyStorage *) __asm__("constructBodyLists__FP9BodyLists");
void releaseBodies(RigidBodyStorage *, int) __asm__("destroyBodyLists__FP9BodyListsi");
void initializeRaceMusic(RaceMusicStorage *) __asm__("constructRaceBGM__FP13MessageHeader");
void releaseRaceMusic(RaceMusicStorage *, int) __asm__("_$_10RaceBGMPS2");

// Space for the scene managers and music a race holds by value. The classes themselves
// belong to the units that build and release them.
struct FlareManagerStorage {
    unsigned char state[9216];
    FlareManagerStorage() { initializeFlares(this); }
    ~FlareManagerStorage() { releaseFlares(this, 0); }
};

struct ParticleManagerStorage {
    void *particles, *active, *freeList, *image;
    const void *dispatch;
    ParticleManagerStorage() { initializeParticles(this); }
    ~ParticleManagerStorage() { releaseParticles(this, 0); }
};

struct RigidBodyStorage {
    void *pool;
    int capacity;
    void *active, *free;
    int highestResource;
    const void *dispatch;
    RigidBodyStorage() { initializeBodies(this); }
    ~RigidBodyStorage() { releaseBodies(this, 0); }
};

struct RaceMusicStorage {
    unsigned char state[2488];
    RaceMusicStorage() { initializeRaceMusic(this); }
    ~RaceMusicStorage() { releaseRaceMusic(this, 0); }
};

#ifdef GT3_EMIT_RACE_PS2_BASE_RTTI
#include "core/race/race_music.h"
#include "game/RaceBGMBase.h"

struct RaceBGMPS2 : RaceBGMBase {
    unsigned char body[2488 - sizeof(RaceBGMBase)];
    virtual ~RaceBGMPS2();
    static void operator delete(void *, unsigned int) __asm__("freeRaceHeapMemory__FPv");
};

#ifdef __GNUG__
#pragma interface
#endif

struct RaceBgmVolumeField {
    unsigned char base[400];
    float volume;
    unsigned char tail[4];
};

inline void RaceMusic::setSettings(const MusicSettings &settings) {
    *reinterpret_cast<MusicSettings *>(&current) = settings;
}

inline unsigned long racePs2DepthOfFieldPtr(unsigned int param_0) {
    return (int)(param_0 + 1448);
}

inline void RaceMusic::saveSettings() {
    *reinterpret_cast<MusicSettings *>(&saved) = *reinterpret_cast<MusicSettings *>(&current);
}

inline void setRaceBgmVolume(unsigned int param_0, float param_1) {
    ((RaceBgmVolumeField *)param_0)->volume = param_1;
}
#endif

struct RacePS2Base : RaceBase {
    int stopRequested;
    SceneEmitter *emitter;
    void *sceneBuffer;
    DepthOfField depthOfField;
    FlareManagerStorage flare;
    ParticlePool particles;
    unsigned char particleState[24];
    ParticleManagerStorage particleManager;
    RigidBodyStorage bodies;
    int padBeforeSceneState, sceneState;
    float fade, fadeDuration;
    int fadeState;
    ErrorEventView errors;
    unsigned char errorState[4];
    RaceMusicStorage music;
    EngineVoices voices;
    ViewBounds bounds;
    RaceInputHeader input;
    unsigned char inputState[48];

#ifdef GT3_EMIT_RACE_PS2_BASE_RTTI
    virtual void destroySlot(int flags) __asm__("destroyRacePs2Base__FPvi");
    void *operator new(unsigned int size);
    void operator delete(void *ptr, unsigned int size);
    virtual void draw(RenderContext *context) __asm__("drawRacePs2BaseFrame__FPvi");
    virtual void v04() __asm__("prepareRacePs2BaseCourseFrame__FPv");
    virtual void begin(int playback) __asm__("prepareScene__11ConsoleRacei");
    virtual int pollEvents() __asm__("pollRaceScene__FPc");
    virtual void advance(float seconds) __asm__("updateEffects__15FrameControllerf");
    virtual void updateFrame() __asm__("updateRacePs2BaseFrame__FPv");
    virtual void endFrame() __asm__("racePs2BaseUpdateNoop");
    virtual void requestStop() __asm__("requestRacePs2BaseStop__FPv");
    virtual void finish() __asm__("closeRaceScene__FP13RaceSceneView");
    virtual void startSound() __asm__("startRacePs2BaseSound__FPv");
    virtual void pauseSound() __asm__("pauseRacePs2BaseSound__FPv");
#if GT3_RACE_RETRY_PARAMETER
    virtual void v42(int mode, int flags) __asm__("runRaceWithRetry__FPvii");
#else
    virtual void v42(int mode) __asm__("runDemoRace__FPvi");
#endif
    virtual int replayEnded() __asm__("restartRacePs2BaseIfRequested__FPv");
    virtual void refreshOverlay() __asm__("racePs2BaseNoop");
    virtual void drawScene(Surface *surface) __asm__("drawScene__12RaceViewportP7Surface");
    virtual void drawOverlay(Surface *surface) __asm__("beforeRaceBasicDraw");
    virtual void v47(Surface *surface) __asm__("processBasicRaceCourse__FP9RaceBasicPv");
    virtual void v48() __asm__("drawViewport__12RaceViewportP7Surfaceif");
    virtual void v49() __asm__("drawRaceScene__FP13RaceSceneView");
    virtual void v50() __asm__("drawShadows__15RaceScenePassesP7Surfacei");
    virtual void v51() __asm__("drawCars__15RaceScenePassesP7Surfaceiif");
    virtual void v52() __asm__("drawReflections__15RaceScenePassesP7Surface");
    virtual void v53() __asm__("drawCarMeters__15RaceScenePasses");
    virtual void v54() __asm__("drawMirror__10RaceMirrorP7Surfacei");
#if GT3_CAR_FRAME_SCENE_PASS
    // The Japanese release has one scene pass fewer.
    virtual void v55() __asm__("processCarFrames__15RaceScenePassesf");
#endif
    virtual void v56() __asm__("drawCourseFlares__15RaceScenePasses");
#else
    RacePS2Base() __asm__("initializeRacePS2__FPv");
    virtual ~RacePS2Base();
    void *operator new(unsigned int size);
    void operator delete(void *ptr, unsigned int size);
#if GT3_RACE_RETRY_PARAMETER
    virtual void v42(int mode, int flags);
#else
    virtual void v42(int mode);
#endif
    virtual int replayEnded();
    virtual void refreshOverlay();
    virtual void drawScene(Surface *surface);
    virtual void drawOverlay(Surface *surface);
    virtual void v47(Surface *surface);
    virtual void v48(); virtual void v49();
    virtual void v50(); virtual void v51(); virtual void v52(); virtual void v53();
    virtual void v54();
#if GT3_CAR_FRAME_SCENE_PASS
    // The Japanese release has one scene pass fewer.
    virtual void v55();
#endif
    virtual void v56();
#endif
};
#else
struct RacePS2Base {
    /* base RaceBase layout unresolved */
    struct RacePS2Base_vtbl *vt;
};
#endif

#endif /* INCLUDE_GAME_RACEPS2BASE_H */
