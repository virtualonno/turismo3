#ifndef GT3_CORE_MENU_CIRCLE_GAUGE_H
#define GT3_CORE_MENU_CIRCLE_GAUGE_H

#include "core/menu/object.h"

class ShowRoomCar;

namespace gt2k_menu {

struct CircleGauge : Item {
    ShowRoomCar *car;
    float startAngle, endAngle, progress, scale, target;
    int enabled, state, timer;

    // The metric is 0 for handling, 1 for top speed and 2 for acceleration.
    CircleGauge(ShowRoomCar *preview, const char *name, const void *resources, int metric);
    virtual void onUpdate() __asm__("onUpdate__Q29gt2k_menu15FadeProgressBar");
    virtual void onDraw() __asm__("onDraw__Q29gt2k_menu15CircleGaugeDraw");
    virtual void onStartHook() __asm__("clearMenuButtonField280__FUi");
    void selectMetric(int metric);
};

} // namespace gt2k_menu

#endif
