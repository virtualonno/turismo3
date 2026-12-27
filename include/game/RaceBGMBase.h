#ifndef INCLUDE_GAME_RACEBGMBASE_H
#define INCLUDE_GAME_RACEBGMBASE_H

#ifdef __GNUG__
#pragma interface
#endif

struct RaceBGMBase {
    void *organization;
#ifdef __cplusplus
    RaceBGMBase();
#ifdef GT3_EMIT_RACE_PS2_BASE_RTTI
    virtual ~RaceBGMBase();
    virtual void update() __asm__("updateCues__12RacePlayback");
    virtual float duration() const __asm__("raceStatsFloatAt__FUiUi");
    virtual int isPlaying() const __asm__("raceStatsWordAt__FUiUi");
    virtual void play(int track, int loop) __asm__("startGroup__12RacePlaybackii");
    virtual void pause() __asm__("pause__9RaceMusic");
    virtual void resume() __asm__("resume__9RaceMusic");
    virtual void stop() __asm__("stopRaceMusicIfNeeded__FPv");
#else
    virtual ~RaceBGMBase();
    virtual void update() __asm__("raceBgmBaseUpdateNoop");
    virtual float duration() const;
    virtual int isPlaying() const;
    virtual void play(int track, int loop) __asm__("raceBgmBaseStartGroup");
    virtual void pause() __asm__("raceBgmBasePause");
    virtual void resume() __asm__("raceBgmBaseResume");
    virtual void stop() __asm__("raceBgmBaseStop");
#endif
    static void *operator new(unsigned int);
    static void operator delete(void *, unsigned int);
#else
    struct RaceBGMBase_vtbl *vt;
#endif
};

#ifdef RACE_BGM_BASE_OWNER
inline void setRaceBgmOrganization(unsigned int param_0, unsigned int param_1) {
    *(unsigned int *)(unsigned char *)(unsigned int)param_0 = param_1;
}

inline int raceBgmOrganization(const int *w) {
    return *w;
}
#endif

#endif
