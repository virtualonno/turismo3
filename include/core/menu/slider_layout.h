#ifndef GT3_CORE_MENU_SLIDER_LAYOUT_H
#define GT3_CORE_MENU_SLIDER_LAYOUT_H

#include "core/menu/smart_index_double_range.h"

namespace gt2k_menu {

struct SliderLayout {
    unsigned char itemHeader[0x160];
    void *callbackTarget;
    unsigned char sliderBody[0x470 - 0x164];
    int step;
    int (*callback)(void *, int, int);
    int mode;
    unsigned char modeTail[0x484 - 0x47c];
    int span;
    int showThumb;
    SmartIndexDoubleRange index;
    int defaultValue;

    void setValue(int value);
    void setRange(int first, int end, int activeFirst, int activeEnd);
    void resetValue();
    void onUpdate();
    inline int hasRangeInline() const {
        return (index.getRange() >= 2) ? 1 : 0;
    }
    int hasRange() const;
};

} // namespace gt2k_menu

#endif
