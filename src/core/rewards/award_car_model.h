#ifndef GT3_CORE_REWARDS_AWARD_CAR_MODEL_H
#define GT3_CORE_REWARDS_AWARD_CAR_MODEL_H

struct ModelBlockOwner;

namespace gt2k_menu {

struct AwardCarModel {
    const char *code;
    const char *modelId;
    ModelBlockOwner *block;
    int colorIndex;
    unsigned colorId;
};

} // namespace gt2k_menu

#endif
