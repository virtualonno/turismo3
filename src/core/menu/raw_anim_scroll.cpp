#include "core/menu/operator_base.h"
#include "core/menu/raw_animation.h"
#include "core/menu/operator_list.h"

namespace gt2k_menu {

RawAnimScroll::RawAnimScroll() {
    m_done = 1;
    m_targetX = 0.0f;
    m_targetY = 0.0f;
    m_velX = 0.0f;
    m_velY = 0.0f;
}

RawAnimScroll::~RawAnimScroll() {}

void RawAnimScroll::onUpdate() {
    if (m_done != 0) {
        return;
    }
    int doneX = 1;
    int doneY = 1;
    float x = m_target->getLocalLeft();
    float y = m_target->getLocalTop();
    float nx = x;
    float ny = y;
    float vx = m_velX;
    float tx = m_targetX;
    float ty = m_targetY;
    float vy = m_velY;

    if (vx != 0.0f) {
        nx = x + vx;
        if (vx < 0.0f) {
            doneX = (nx <= tx);
        } else {
            doneX = (nx >= tx);
        }
        if (doneX) {
            nx = tx;
        }
    }

    if (vy != 0.0f) {
        ny = y + vy;
        if (vy < 0.0f) {
            doneY = (ny <= ty);
        } else {
            doneY = (ny >= ty);
        }
        if (doneY) {
            ny = ty;
        }
    }

    m_target->setLocalLeft(nx);
    m_target->setLocalTop(ny);
    m_done = doneX && doneY;
}

void RawAnimScroll::start(float targetX, float targetY) {
    m_done = 1;
    if (m_target != 0) {
        m_targetX = targetX;
        m_targetY = targetY;
        float dx = targetX - m_target->getLocalLeft();
        float dy = targetY - m_target->getLocalTop();
        m_done = 0;
        m_velX = dx * 0.25f;
        m_velY = dy * 0.25f;
    }
}

} // namespace gt2k_menu
