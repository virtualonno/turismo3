#ifndef GT3_CORE_MENU_RAW_ANIMATION_H
#define GT3_CORE_MENU_RAW_ANIMATION_H

#include "core/menu/object.h"
#include "core/menu/raw_factory.h"

namespace gt2k_menu {

class RawAnimation : public Object {
protected:
    RawWindow *m_target;

public:
    RawAnimation();
    virtual ~RawAnimation();
    virtual void onUpdate();
    virtual void setTarget(RawWindow *target);

    void update();
    RawWindow *getTarget() const;
};

class RawAnimScroll : public RawAnimation {
protected:
    int m_done;
    float m_targetX;
    float m_targetY;
    float m_velX;
    float m_velY;

public:
    RawAnimScroll();
    virtual ~RawAnimScroll();
    virtual void onUpdate();

    void start(float targetX, float targetY);
};

} // namespace gt2k_menu

#endif
