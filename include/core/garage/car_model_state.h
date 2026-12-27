#ifndef CORE_GARAGE_CAR_MODEL_STATE_H
#define CORE_GARAGE_CAR_MODEL_STATE_H

#include "core/graphics/model_commands.h"

struct ModelResource;

namespace CarModel {
struct Callback : ModelSet::Callback {
    int flag;
    int forcedLevel;
    float threshold;
    float weights[4];
    float scale;

    Callback();
    virtual ~Callback();
    virtual int select(int index);
    virtual int chooseLevel(float size);
};
}

struct ModelFlagHistory {
    signed char samples[4];

    void fill(int flag);
    void push(int flag);
    float fraction() const;
};

/* The body of a car. The members before the model are its CarModel::Callback, which
   a drawing model asks for the level of detail, the branches of its command lists and
   the weights of its animated shapes. */
struct CarModelState {
#ifdef CAR_MODEL_STATE_CALLBACK_MEMBER
    CarModel::Callback callback;
#else
    const void *dispatch;
    int flag;
    int forcedLevel;
    float threshold;
    float weights[4];
    float scale;
#endif
    ModelResource *model;
    int variant, slotLimit;
    float fade;
    ModelFlagHistory history;

    CarModelState();
    ~CarModelState();
    void draw();
    void drawModel();
    void drawDetail();
    void beginPass();
    void endPass();
    void drawPass();
    void setFlag(int value);
    void resetFlag(int value);
    void setWeight(unsigned index, float value);
};

#endif
