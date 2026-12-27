#ifndef GT3_CORE_REWARDS_TROPHY_WEIGHT_H
#define GT3_CORE_REWARDS_TROPHY_WEIGHT_H

// The model a trophy is shown with, by name.
struct TrophyName {
    const char *name;

    TrophyName(const char *trophyName) : name(trophyName) {}
};

// Championship trophy model name and draw selection weight.
struct TrophyWeight {
    const char *name;
    float weight;

    TrophyWeight(const char *trophyName, float trophyWeight) : name(trophyName), weight(trophyWeight) {}
    float weightAt(float rating) const;
};

#endif
