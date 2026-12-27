#ifndef GT3_CORE_MENU_CALIBRATION_ITEM_H
#define GT3_CORE_MENU_CALIBRATION_ITEM_H

#include "core/menu/object.h"
#include "core/system/control.h"

#ifdef __GNUG__
#pragma interface
#endif

namespace gt2k_menu {

struct CalibrationItem : Item {
    void *owner;
    char *config;
    int port, type, axis;
    Control input;
    unsigned low, high, center;
    float origin, extent;
    Item pinch;
    int minimumSpan;

    CalibrationItem(void *name, void *resources, void *menu, void *settingsBase,
                    int portIndex, int deviceType, void *axisIndex);
    virtual ~CalibrationItem();
    virtual void onDraw();
    void updateRange();

    static unsigned settingsIn(char *base) { return reinterpret_cast<unsigned>(base + 1592); }
    unsigned settings() const { return settingsIn(config); }
    bool expand(unsigned value) {
        if (high < value) high = value;
        if (low > value) low = value;
        return static_cast<int>(high - low) > minimumSpan;
    }
    float barX(unsigned value) const {
        return origin + extent * ((value - 512.0f) * (1.0f / 1024.0f));
    }
    float barY(unsigned value) const {
        return origin - extent * ((256.0f - value) * (1.0f / 256.0f));
    }
};

} // namespace gt2k_menu

#endif
