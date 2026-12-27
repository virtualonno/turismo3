#ifndef GT3_CORE_REWARDS_TROPHY_ITEM_H
#define GT3_CORE_REWARDS_TROPHY_ITEM_H

#ifdef __GNUG__
#pragma interface
#endif

#include "core/graphics/prize_model.h"
#include "core/menu/object.h"

namespace gt2k_menu {

// Accumulates four to seven antialiased views of a trophy over the screen.
void drawTrophy(PrizeBase *prize, float weight, float distance, float radius, float x, float y,
                int samples, PrizeDrawCallback *callback);

// The model is read anew for each size.
static inline float trophyWidth(const volatile PrizeBase *prize) {
    PrizeModel *model = prize->model;
    return model ? model->width : 0.0f;
}

static inline float trophyHeight(const volatile PrizeBase *prize) {
    PrizeModel *model = prize->model;
    return model ? model->height : 0.0f;
}

// A page item that waits, fades a trophy model in and then keeps it on the screen.
class TrophyItem : public Item {
protected:
    enum { Waiting, FadingIn, Shown };

    PrizeBase *m_prize;
    float m_alpha;
    int m_samples;
    unsigned int m_frame, m_startFrame, m_endFrame;
    char m_state;

public:
    TrophyItem(PrizeBase *prize, int samples, float delay, float duration);
    virtual ~TrophyItem() {
        if (m_prize) {
            m_prize->hide();
            m_prize->release();
        }
    }
    virtual void onUpdate();
    virtual void onDraw() {
        const volatile PrizeBase *prize = const_cast<PrizeBase *volatile &>(m_prize);
        if (prize) {
            float width = trophyWidth(prize);
            float height = trophyHeight(prize);
            drawTrophy(m_prize, m_alpha, width, height, 0.0f, 0.0f, m_samples, 0);
        }
    }
    void setAlpha(float alpha) {
        m_alpha = alpha;
        if (m_alpha < 0.0) {
            m_alpha = 0.0f;
        } else if (m_alpha > 1.0f) {
            m_alpha = 1.0f;
        }
    }
    float alpha() const { return m_alpha; }
};

// The championship trophy stands beside the text of its page.
class ChampionShipTrophyItem : public TrophyItem {
public:
    ChampionShipTrophyItem(PrizeBase *prize, int samples, float delay, float duration);
    virtual void onDraw();
};

} // namespace gt2k_menu

#endif
