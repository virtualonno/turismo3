#ifdef __GNUG__
#pragma interface
#endif

#ifndef GT3_CORE_HUD_MINI_PRIZE_DEFERRED_H
#define GT3_CORE_HUD_MINI_PRIZE_DEFERRED_H

#ifdef MINI_PRIZE_OWNER
#include "core/hud/mini_prize.h"

// Deferred #pragma implementation inlines are emitted in reverse definition order.
inline const PrizeModelSetContext *MiniPrize::prizeData() const {
    return &context;
}

inline PrizeModelSetContext *MiniPrize::prizeData() {
    return &context;
}

inline void MiniPrize::advance(PrizeModelSetContext *target) {
    if (model)
        model->advance(target);
}

inline void MiniPrize::present(PrizeModelSetContext *prize) {
    if (model)
        model->present(prize);
}

inline const char *MiniPrize::gradeName() const {
    return licensePrizeName(context.first.words[0]);
}

inline void MiniPrize::setPrize(const PrizeKey *key, int newStyle, int enabled, int a, int b, int c) {
    active = newStyle;
    visible = enabled;
    load(key, a, b, c);
}

inline int miniPrizeModelFieldPtr(unsigned int param_0) {
    return param_0 + 148;
}
#endif

#endif
