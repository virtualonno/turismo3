#ifndef CORE_RACE_TRANSITION_OBJECT_H
#define CORE_RACE_TRANSITION_OBJECT_H

#ifdef __GNUG__
#pragma interface
#endif

#include "core/race/game_object.h"
#include "gt3/edition.h"

/* The Japanese release stores no transition mode and draws no blinking mark. */
#define TRANSITION_HAS_MODE GT3_REVISED_HUD_EVENTS
#define TRANSITION_HAS_MARK GT3_REVISED_HUD_EVENTS

class Surface;

// What the race shows while the picture changes: it draws over the last frame.
class TransitionObject : public GameObject {
protected:
#if TRANSITION_HAS_MODE
    int m_mode;
#endif
#if TRANSITION_HAS_MARK
    int m_timer;
    int m_blink;
#endif

public:
    virtual void draw(RenderContext *context);
    virtual void reset();
    virtual int isFinished();

#if TRANSITION_HAS_MODE
    void setMode(int mode) { m_mode = mode; }
#endif
#if TRANSITION_HAS_MARK
    void drawMark(Surface *surface);
#endif
};

// Resets the chosen transition and makes it the current game object.
#if TRANSITION_HAS_MODE
void startTransition(int kind, int mode);
#else
void startTransition(int kind);
#endif

#endif
