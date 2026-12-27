#ifndef GT3_CORE_RACE_RESULT_BARS_H
#define GT3_CORE_RACE_RESULT_BARS_H

#include "game/ResultBar.h"

struct RaceMenuPage;

struct ResultTitleBar : public ResultBar {
    gt2k_menu::Transitive *titles[3];

    virtual ~ResultTitleBar() {}
    void load(RaceMenuPage *page);
};

struct ResultTermBar : public ResultBar {
    virtual ~ResultTermBar() {}
    void load(RaceMenuPage *page);
};

#endif
