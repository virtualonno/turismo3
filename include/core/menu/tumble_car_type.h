#ifndef GT3_CORE_MENU_TUMBLE_CAR_TYPE_H
#define GT3_CORE_MENU_TUMBLE_CAR_TYPE_H

#include "core/menu/object.h"
#include "core/system/video_mode.h"

namespace gt2k_menu {

struct TumbleIdleTarget {
    unsigned char pad[0x2b8];
    int flag;
};

class TumbleCar : public Object {
    TumbleIdleTarget *m_model;
    void *m_owner;
    float *m_angle;
    int m_state;
    int m_timer;

public:
    TumbleCar(void *model, void *owner, float *angle) {
        m_model = static_cast<TumbleIdleTarget *>(model);
        m_owner = owner;
        m_angle = angle;
        m_state = 0;
        m_timer = VideoFrameRate / 2;
    }
    virtual void onUpdate() __asm__("update__Q29gt2k_menu15TumbleIdleState");
};

} // namespace gt2k_menu

#endif
