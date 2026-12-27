#pragma implementation "transition_object.h"
#pragma implementation "transition_kinds.h"
#include "core/race/transition_object.h"
#include "transition_kinds.h"

extern "C" {
void pglLoadIdentity();
void pglColor3f(float r, float g, float b);
}

void setGameObject(GameObject *object);

// The mark starts blinking after the transition has been up for three seconds.
void TransitionObject::reset() {
#if TRANSITION_HAS_MARK
    m_blink = 0;
    m_timer = 3 * VideoFrameRate;
#endif
}

// Sets up a flat 640 by 448 projection without depth or texture for the transitions to draw in.
void TransitionObject::draw(RenderContext *context) {
    Surface *surface = (Surface *)context;
    pglField(1);
    surface->bindDraw();
    pglMatrixMode(1);
    pglLoadIdentity();
    pglOrtho(0.0f, 640.0f, 448.0f, 0.0f, 0.0f, 100.0f);
    pglMatrixMode(0);
    pglLoadIdentity();
    pglDisable(4);
    pglDisable(6);
    pglDisable(5);
    pglDisable(3);
    pglDisable(15);
    pglEnable(12);
    pglBlendFunc(1, 1, 1, 1);
    pglTexParameter(0, 1);
    pglTexParameter(1, 0);
}

#if TRANSITION_HAS_MARK
// A square in the corner that blinks every 32 frames once the timer has run out.
void TransitionObject::drawMark(Surface *surface) {
    if (m_timer != 0) {
        m_timer--;
        return;
    }
    int phase = ++m_blink >> 5;
    surface->bindDraw();
    phase &= 1;
    pglDisable(5);
    pglDisable(4);
    pglDisable(6);
    if (phase == 0) {
        pglColor3f(0.9f, 0.9f, 0.9f);
    } else {
        pglColor3f(0.0f, 0.0f, 0.0f);
    }
    pglFillRect(20, 20, 36, 36);
}
#endif

int TransitionObject::isFinished() {
    return 1;
}

// The transitions startTransition chooses from, by kind 0 to 3.
static FadeoutTransitionObject s_fadeout;
static DelayFadeoutTransitionObject s_delayFadeout;
static LineoutTransitionObject s_lineout;
static ComboutTransitionObject s_combout;

#if TRANSITION_HAS_MODE
void startTransition(int kind, int mode)
#else
void startTransition(int kind)
#endif
{
    TransitionObject *obj = 0;
    switch (kind) {
    case 0:
        obj = &s_fadeout;
        break;
    case 1:
        obj = &s_delayFadeout;
        break;
    case 2:
        obj = &s_lineout;
        break;
    case 3:
        obj = &s_combout;
        break;
    }
    if (obj) {
#if TRANSITION_HAS_MODE
        obj->setMode(mode);
#endif
        obj->reset();
        setGameObject(obj);
    }
}
