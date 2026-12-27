#include "core/menu/operator_base.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#include "core/menu/operator_list.h"
#include "core/menu/handicap_item.h"

namespace gt2k_menu {

HandicapItem::HandicapItem(void *data, void *player, void *def, void *texture)
    : Item(def, texture),
      m_data(static_cast<HandicapData *>(data)),
      m_player(reinterpret_cast<int>(player)),
      m_marker((m_player == 1) ? "handi_1p" : "handi_2p", texture) {
    float targetX;
    float targetW;
    float w = m_scaleX;
    float x = m_posX.position;
    m_base = x - w * 0.5f;
    m_step = w / 150.0f;
    compute(&targetX, &targetW);
    m_springX.moveTo(targetX);
    m_springWidth.moveTo(targetW);
}

void HandicapItem::compute(float *out, float *delta) const {
    float v = (float)m_data->count * m_step;
    *delta = v;
    if (m_player == 1) {
        if (v > 0.0f) {
            *delta = 0.0f;
        } else {
            *delta = -v;
        }
    } else {
        if (v < 0.0f) {
            *delta = 0.0f;
        }
    }
    *out = m_base + *delta * 0.5f;
}

void HandicapItem::onUpdate() {
    Item::onUpdate();
    m_marker.Item::onUpdate();
}

struct HandicapChildItem {
    Item base;
    float width() const { return base.m_scaleX; }
    void setPosX(float x) { base.m_posX.setPosition(x); }
    void setPosY(float y) { base.m_posY.setPosition(y); }
};

void HandicapItem::onDraw() {
    float x;
    float w;
    compute(&x, &w);
    m_springX.lerp(x, 0.15f);
    m_springWidth.lerp(w, 0.15f);
    m_posX.setPosition(m_springX.getPosition());
    m_scaleX = m_springWidth.getPosition();
    Item::onDraw();
    HandicapChildItem *child = reinterpret_cast<HandicapChildItem *>(&m_marker);
    child->setPosX(
        getGlobalX() +
        m_springWidth.getPosition() * 0.5f +
        child->width() * 0.5f);
    child->setPosY(getGlobalY());
    child->base.Item::onDraw();
}

} // namespace gt2k_menu
