#ifndef GT3_CORE_RACE_RACE_OPTION_LIMITS_H
#define GT3_CORE_RACE_RACE_OPTION_LIMITS_H

#include "core/race/dynamics_conductor.h"

enum OptionState { OptionsFixed, OptionsAdjustable };

struct GridCarOptions {
    char pad[8412];
    struct Settings {
        char pad[316];
        OptionState state;
    } *settings;
    int position, secondary, primary;
};

struct OptionGrid {
    char pad[24];
    struct Entries {
        int pad[2];
        GridCarOptions **cars;
    } *entries;
};

static inline GridCarOptions *gridOptions(DynamicsConductor *race, int index) {
    return ((OptionGrid *)race->race)->entries->cars[index];
}

#endif
