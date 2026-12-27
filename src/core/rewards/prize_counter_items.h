#ifndef CORE_REWARDS_PRIZE_COUNTER_ITEMS_H
#define CORE_REWARDS_PRIZE_COUNTER_ITEMS_H

#if defined(__GNUG__) && defined(GT3_PRIZE_COUNTER_ITEMS_INTERFACE)
#pragma interface
#endif

#include "core/menu/object.h"
#include "core/menu/paged_control_base.h"
#include "core/menu/result_text.h"
#include "core/rewards/prize_counter.h"
#include "core/system/pdistd_print_format.h"
#include "core/system/video_mode.h"

extern const char *PrizeTranslations[2];

namespace gt2k_menu {

// The shadow behind the running amount.
class PrizeCounterShadowItem : public Item {
    PrizeCounter *m_counter;

public:
    PrizeCounterShadowItem(PrizeCounter *counter, const ItemDef *def, int texture)
        : Item(reinterpret_cast<int>(def), texture), m_counter(counter) {
        setText("");
    }
    virtual void onDraw() {
        char credits[64];
        char text[64];
        formatCreditsString(credits, m_counter->current());
        pdistd::sprintf(text, "Cr. %s", credits);
        setText(text);
        Item::onDraw();
    }
};

// The running amount. It starts the count and lets the player speed it up, then skip it.
class PrizeCounterControlItem : public Item {
    enum { Waiting, Counting, Done };

    PrizeCounter *m_counter;
    ControlBase *m_control;
    int m_frame, m_startFrame;
    char m_presses;
    char m_state;

public:
    PrizeCounterControlItem(PrizeCounter *counter, ControlBase *control, int startFrame, const ItemDef *def, int texture)
        : Item(reinterpret_cast<int>(def), texture), m_counter(counter), m_control(control),
          m_frame(0), m_startFrame(startFrame), m_presses(0), m_state(Waiting) {
        setText("");
        m_counter->start();
    }
    virtual void onUpdate() {
        switch (m_state) {
        case Waiting:
            if (m_startFrame < m_frame) {
                m_state = Counting;
            }
            break;
        case Counting:
            if (m_control->getPad0()->isDecided()) {
                switch (m_presses) {
                case 0:
                    m_counter->setScale(3.0f);
                    break;
                case 1:
                    m_counter->skip();
                    break;
                }
                m_presses++;
            }
            m_counter->update();
            if (m_counter->isFinished()) {
                m_frame = 0;
                m_state = Done;
            }
            break;
        case Done:
            break;
        }
        m_frame++;
        Item::onUpdate();
    }
    virtual void onDraw() {
        char credits[64];
        char text[64];
        formatCreditsString(credits, m_counter->current());
        pdistd::sprintf(text, "Cr. %s", credits);
        setText(text);
        Item::onDraw();
    }
};

// What is left of the prize. It fades in, waits for the count to finish and fades out.
class PrizeCounterRemainItem : public Item {
    enum { FadingIn, Counting, Holding, FadingOut, Hidden };

    float m_fade;
    PrizeCounter *m_counter;
    ControlBase *m_control;
    int m_holdFrames;
    char m_state;

public:
    PrizeCounterRemainItem(PrizeCounter *counter, ControlBase *control, const ItemDef *def, int texture)
        : Item(reinterpret_cast<int>(def), texture), m_fade(0.0f), m_counter(counter), m_control(control),
          m_holdFrames(0), m_state(FadingIn) {
        setText("");
    }
    virtual void onUpdate() {
        Item::onUpdate();
        switch (m_state) {
        case FadingIn:
            m_fade += 1.0f / VideoFrameRate;
            if (1.0f <= m_fade) {
                m_fade = 1.0f;
                m_state = Counting;
            }
            break;
        case Counting:
            if (m_counter->isFinished()) {
                m_state = Holding;
            }
            break;
        case Holding:
            m_holdFrames++;
            if (m_holdFrames >= VideoFrameRate + 1) {
                m_state = FadingOut;
            }
            break;
        case FadingOut:
            m_fade -= 1.0f / VideoFrameRate;
            if (m_fade <= 0.0f) {
                m_fade = 0.0f;
                m_state = Hidden;
            }
            break;
        case Hidden:
            break;
        }
    }
    virtual void onDraw() {
        char credits[64];
        char text[64];
        formatCreditsString(credits, m_counter->remaining());
        pdistd::sprintf(text, "%s Cr. %s", PrizeTranslations[0], credits);
        setText(text);
        m_alpha = m_fade;
        Item::onDraw();
    }
};

} // namespace gt2k_menu

#endif
