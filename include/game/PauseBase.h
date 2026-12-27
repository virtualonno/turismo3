#ifndef INCLUDE_GAME_PAUSEBASE_H
#define INCLUDE_GAME_PAUSEBASE_H

struct Control;
class RaceOrganization;
class Surface;

// What a pause screen asks of the paused race after each frame of input.
enum PauseChoice {
    PauseNone,
    PauseStay,
    PauseTimedOut,
    PauseContinue,
    PauseExit,
    PauseRetry
};

// Counts the frames since the last input, so that an unattended pause screen times out.
struct PauseBase {
    int elapsedFrames;
    int timeoutFrames;

    PauseBase();
    virtual ~PauseBase();
    virtual void reset();
    virtual int update(Control *control, RaceOrganization *organization);
    virtual void draw(Surface *surface);
    void setTimeout(int seconds);
    int tickTimeout();
    void restartTimeout();
};

#endif /* INCLUDE_GAME_PAUSEBASE_H */
