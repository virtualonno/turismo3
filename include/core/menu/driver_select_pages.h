#ifndef GT3_CORE_MENU_DRIVER_SELECT_PAGES_H
#define GT3_CORE_MENU_DRIVER_SELECT_PAGES_H

#include "gt3/edition.h"

#include "core/menu/control_base.h"
#include "core/menu/selection_widgets.h"
#include "core/menu/smart_index.h"

#ifdef __GNUG__
#pragma interface
#endif

namespace gt2k_menu {

struct SelectionKeys : Control {
    int steeringGap;
    int up;
    int down;
    int left;
    int right;
    int extra[2];
    int start;
    int select;
    int confirm;
    int cancel;
};

// The car, transmission, handling and tire rows of the arcade setup page.
class DriverSelectPages : public ControlBase {
    unsigned char driverState[14580 - 652];
    SmartIndexT<int> trialCar;
    unsigned char trialGap[14612 - 14604];
    SmartIndexT<int> color;
    SmartIndexT<int> handling;
    SmartIndexT<int> transmission;
    SmartIndexT<int> tires;
#if !GT3_DUAL_MPEG_RPC
    unsigned char tiresGap[14860 - 14708];
#else
    unsigned char tiresGap[14892 - 14708];
#endif
    int entryMode;

    const SelectionKeys *keys() const { return reinterpret_cast<const SelectionKeys *>(this); }
    SelectionWidgets *widgets() { return reinterpret_cast<SelectionWidgets *>(this); }
    DrivingOptions *options() { return reinterpret_cast<DrivingOptions *>(this); }

public:
    int selectCarRow(int result);
    int selectTrialCar(int result);
    int selectHandling(int result);
    int selectTransmission(int result);
    int selectTires(int result);
};

} // namespace gt2k_menu

#endif
