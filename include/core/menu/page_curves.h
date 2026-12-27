#ifndef GT3_CORE_MENU_PAGE_CURVES_H
#define GT3_CORE_MENU_PAGE_CURVES_H

namespace gt2k_menu {

struct CurveKey { float time, value; };
struct PageCurve { int id, count; CurveKey *keys; };

/* How strongly each shape of an icon model shows over time. */
struct PageCurves {
    int data[3];
    int count;
    PageCurve *curves;
    float sample(int index, float time) const;
};

} // namespace gt2k_menu

#endif
