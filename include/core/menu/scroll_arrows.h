#ifndef GT3_CORE_MENU_SCROLL_ARROWS_H
#define GT3_CORE_MENU_SCROLL_ARROWS_H

#include "gt3/edition.h"

#include "core/menu/menu_spring.h"

namespace gt2k_menu {

struct ScrollRange {
    int value, minimum, limit;
    enum Mode { Wrap, Clamp } clamp;
    bool atStart() const { return clamp == Clamp && value <= minimum; }
    bool atEnd() const { return clamp == Clamp && value + 1 >= limit; }
};

struct ScrollArrow {
    char prefix[0xac];
    int visible;
};

struct ScrollTarget {
    char prefix[0x104];
    float x, y;
};

struct ScrollMotion {
    char prefix[0x20];
    MenuSpring x, y;
    char layout[0x64];
    ScrollTarget *target;
    int state;
};

class ScrollArrows {
#if !GT3_DUAL_MPEG_RPC
    char prefix[0x3a18];
#else
    char prefix[0x3a38];
#endif
protected:
    void *listPanel;
private:
    ScrollArrow *previous;
    ScrollArrow *next;
public:
    void update(const ScrollRange &range);
    void clear();
    void attach(ScrollMotion &motion, ScrollTarget *target);
};

} // namespace gt2k_menu

#endif
