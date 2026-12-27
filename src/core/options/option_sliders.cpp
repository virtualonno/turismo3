#include "core/menu/display_settings.h"
#include "core/menu/named_entry.h"
#include "core/menu/shortmenu_option_items.h"
#include "gt3/edition.h"
#include "core/menu/operator_base.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#include "core/menu/operator_list.h"
#include "core/menu/button_cell_type.h"
#include "core/menu/smart_index_double_range.h"

namespace gt2k_menu {

#if GT3_SCREEN_POSITION_ADJUST
// The European release can move the picture on the television.
struct DisplayOptionPage {
    unsigned char page[0xe58];
    DisplaySettings display;
};

int applyHorizontalOffset(DisplayOptionPage *page, int value) {
    page->display.setHorizontal(value);
    return 1;
}

OptionSliderSpec makeHorizontalSlider(const DisplayOptionPage *page) {
    return OptionSliderSpec(-16, 17, page->display.horizontal, 1, (void *)applyHorizontalOffset, 1);
}

int applyVerticalOffset(DisplayOptionPage *page, int value) {
    page->display.setVertical(value);
    return 1;
}

OptionSliderSpec makeVerticalSlider(const DisplayOptionPage *page) {
    return OptionSliderSpec(-16, 17, page->display.vertical, 1, (void *)applyVerticalOffset, 1);
}
#endif

int setRaceLaps(ShortmenuOptionState *state, int laps) {
    state->raceLaps = laps;
    return 1;
}

OptionSliderSpec makeRaceLapsSlider(const ShortmenuOptionState *state) {
    return OptionSliderSpec(1, 100, state->raceLaps, 1, (void *)setRaceLaps, 1);
}

int setSplitRaceLaps(ShortmenuOptionState *state, int laps) {
    state->splitRaceLaps = laps;
    return 1;
}

OptionSliderSpec makeSplitRaceLapsSlider(const ShortmenuOptionState *state) {
    return OptionSliderSpec(1, 100, state->splitRaceLaps, 1, (void *)setSplitRaceLaps, 1);
}

int setSplitHandicap(ShortmenuOptionState *state, int handicap) {
    state->splitHandicap = handicap;
    return 1;
}

OptionSliderSpec makeSplitHandicapSlider(const ShortmenuOptionState *state) {
    return OptionSliderSpec(-150, 151, state->splitHandicap, 5, (void *)setSplitHandicap, 1);
}

typedef OptionSliderSpec (*OptionSliderFactory)(const ShortmenuOptionState *state);

// Slider items of the option page, looked up by name.
NamedEntry<OptionSliderFactory> g_optionValues[] = {
    NamedEntry<OptionSliderFactory>("slider_race_laps", makeRaceLapsSlider),
#if GT3_SCREEN_POSITION_ADJUST
    NamedEntry<OptionSliderFactory>("slider_screen_adjust_h", (OptionSliderFactory)makeHorizontalSlider),
    NamedEntry<OptionSliderFactory>("slider_screen_adjust_v", (OptionSliderFactory)makeVerticalSlider),
#endif
    NamedEntry<OptionSliderFactory>("slider_split_handicap", makeSplitHandicapSlider),
    NamedEntry<OptionSliderFactory>("slider_split_race_laps", makeSplitRaceLapsSlider),
};

int g_optionValueCount = sizeof(g_optionValues) / sizeof(g_optionValues[0]);

} // namespace gt2k_menu
