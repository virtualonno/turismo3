#ifndef CORE_RACE_TRANSITION_KINDS_H
#define CORE_RACE_TRANSITION_KINDS_H

#ifdef __GNUG__
#pragma interface
#endif

#include "core/graphics/pgl.h"
#include "core/graphics/surface.h"
#include "core/race/transition_object.h"
#include "core/system/pdistd_random.h"
#include "core/system/video_mode.h"

enum { transitionHeight = VideoHeight };

// Darkens the whole picture a little more with every frame.
class FadeoutTransitionObject : public TransitionObject {
public:
    virtual void draw(RenderContext *context) {
        TransitionObject::draw(context);
        pglEnable(6);
        pglAlphaFunc(66, 1.0f);
        pglColor(0x0c0c0c0c);
        pglFillRect(0, 0, 640, transitionHeight);
#if TRANSITION_HAS_MARK
        drawMark((Surface *)context);
#endif
    }
};

// Leaves the picture alone for ten frames and then darkens it quickly.
class DelayFadeoutTransitionObject : public TransitionObject {
    int m_delay;

public:
    virtual void reset() {
#if TRANSITION_HAS_MARK
        TransitionObject::reset();
#endif
        m_delay = 10;
    }

    virtual void draw(RenderContext *context) {
        if (m_delay > 0) {
            m_delay--;
            return;
        }
        TransitionObject::draw(context);
        pglEnable(6);
        pglAlphaFunc(66, 1.0f);
        pglColor4f(0.1f, 0.1f, 0.1f, 0.5f);
        pglFillRect(0, 0, 640, transitionHeight);
#if TRANSITION_HAS_MARK
        drawMark((Surface *)context);
#endif
    }
};

// Closes in from both sides with one-pixel columns, leaving every second column open.
class LineoutTransitionObject : public TransitionObject {
    int m_pos;

public:
    virtual void reset() {
#if TRANSITION_HAS_MARK
        TransitionObject::reset();
#endif
        m_pos = 0;
    }

    virtual void draw(RenderContext *context) {
        TransitionObject::draw(context);
        pglDisable(6);
        pglColor(0);
        for (int x = 0; x < m_pos; x += 2) {
            pglFillRect(x, 0, x + 1, transitionHeight);
            pglFillRect(639 - x, 0, 640 - x, transitionHeight);
        }
        m_pos += 16;
    }
};

// Pushes 256 two-line bars in from the left.
class ComboutTransitionObject : public TransitionObject {
    float m_thresholds[256];

public:
    // Starts each bar up to half a screen left of the edge, so the bars arrive unevenly.
    virtual void reset() {
#if TRANSITION_HAS_MARK
        TransitionObject::reset();
#endif
        unsigned int seed = 100;
        for (int i = 0; i < 256; i++) {
            m_thresholds[i] = pdistd::randRange(&seed, -320.0f, 0.0f);
        }
    }

    virtual void draw(RenderContext *context) {
        TransitionObject::draw(context);
        pglEnable(6);
        pglAlphaFunc(66, 1.0f);
        pglColor(0x60202020);
        for (int i = 0; i < 256; i++) {
            if (m_thresholds[i] >= 1.0f) {
                pglFillRect(0, i * 2, (int)m_thresholds[i], i * 2 + 2);
            }
            m_thresholds[i] += 1600.0f / VideoFrameRate;
        }
#if TRANSITION_HAS_MARK
        drawMark((Surface *)context);
#endif
    }
};

#endif
