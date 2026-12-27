#ifndef GT3_CORE_REWARDS_CAR_GET_MENU_CAMERA_H
#define GT3_CORE_REWARDS_CAR_GET_MENU_CAMERA_H

#ifdef __GNUG__
#pragma interface
#endif

#include "core/camera/menu_car_camera.h"
#include "prize_orbit.h"

namespace gt2k_menu {

extern CameraDispatch carGetMenuCameraDispatch;

struct CarGetMenuCamera : MenuCarCamera {
    int phase;
    unsigned int active : 8;

#ifdef GT3_CAR_GET_MENU_CAMERA_OUT_OF_LINE
    CarGetMenuCamera();
#else
    CarGetMenuCamera() {
        dispatch = &carGetMenuCameraDispatch;
        phase = 0;
        active = 0;
    }
#endif
    void markActive();
    void applyView() const;
    void update(PrizeOrbit *orbit, int index, int count);
};

} // namespace gt2k_menu

#endif
