#ifndef GT3_CORE_HUD_PRIZE_MODEL_CONTEXT_TYPES_H
#define GT3_CORE_HUD_PRIZE_MODEL_CONTEXT_TYPES_H

#ifndef CORE_GRAPHICS_PRIZE_MATRIX_H
class PrizeModelSetContext {
public:
    virtual ~PrizeModelSetContext() {}
};
#endif

class CallBackWhenPrizeRendering {
public:
    virtual ~CallBackWhenPrizeRendering() {}
};

#endif
