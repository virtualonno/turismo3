#ifndef INCLUDE_GAME_RACEBASIC_H
#define INCLUDE_GAME_RACEBASIC_H

#include "common/types.h"
#include "game/fwd.h"

#ifdef __cplusplus
#include "core/hud/race_display_base.h"
#include "game/PauseBase.h"
#include "game/RacePS2Base.h"

struct ShotView;

// A pause screen as the race drives it. Every screen draws from the surface alone, so the
// classes themselves leave out what the race passes behind it.
struct RacePauseScreen {
    int elapsedFrames, timeoutFrames;
    virtual ~RacePauseScreen();
    virtual void reset();
    virtual int update(Control *control, void *organization);
    virtual void draw(Surface *surface, void *organization, ShotView *view);
};

// The results a race shows at its end.
struct RaceResultScreen {
    int complete, carIndex;
    virtual ~RaceResultScreen();
    virtual void initialize(void *organization, int playback);
    virtual void reset();
    virtual void advance(void *organization, Control *control);
    virtual void draw(Surface *surface, void *organization);
};

// A race with the screens laid over it.
class RaceBasic : public RacePS2Base {
public:
    RacePauseScreen *pause;
    RaceResultScreen *result;
    RaceDisplayBase *display;
    int layout;
    unsigned char reservedLayout[0xc8c0 - 0xc890];

    static RaceBasic *create();
    static RaceBasic *construct(void *memory);
    virtual ~RaceBasic();
};
#else
struct RaceBasic {
    /* base RacePS2Base layout unresolved */
    struct RaceBasic_vtbl *vt;
};
#endif

#endif /* INCLUDE_GAME_RACEBASIC_H */
