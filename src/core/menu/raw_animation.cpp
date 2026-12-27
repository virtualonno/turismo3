#include "core/menu/operator_base.h"
#include "core/menu/raw_animation.h"
#include "core/menu/operator_list.h"

namespace gt2k_menu {

RawAnimation::RawAnimation() {
    m_target = 0;
}

RawAnimation::~RawAnimation() {}

void RawAnimation::update() {
    if (m_target != 0) {
        onUpdate();
    }
}

void RawAnimation::setTarget(RawWindow *target) {
    m_target = target;
}

void RawAnimation::onUpdate() {}

RawWindow *RawAnimation::getTarget() const {
    return m_target;
}

} // namespace gt2k_menu
