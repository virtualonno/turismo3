#include "core/graphics/pgl.h"
#include "core/graphics/pgl_matrix.h"
#include "core/menu/operator_base.h"
#include "core/menu/operator_list.h"
#include "core/menu/circle_gauge.h"
#include "core/menu/menu_color.h"
#include "core/race/show_room_car.h"

extern "C" void drawRing(float start, float end, float thickness,
                         unsigned int outer, unsigned int inner, int segments);

namespace gt2k_menu {

CircleGauge::CircleGauge(ShowRoomCar *preview, const char *name, const void *resources, int metric)
    : Item(name, resources), car(preview), startAngle(30.0f), endAngle(230.0f),
      progress(0.0f), scale(1.0f), target(0.0f), enabled(1), state(0), timer(0) {
    selectMetric(metric);
}

} // namespace gt2k_menu

void clearMenuButtonField280(unsigned int param_0) {
    *(unsigned int *)(unsigned char *)(param_0 + 280) = 0;
    return;
}

namespace gt2k_menu {

void CircleGauge::selectMetric(int metric) {
    int value;
    switch (metric) {
    case 0: {
        value = reinterpret_cast<unsigned char *>(car)[12];
        if (value <= 0) value = 7;
        target = value * 0.1f;
        break;
    }
    case 1: {
        int speed = car->topSpeed(0x6b6d7068, 1);
        if (speed <= 0) speed = 7;
        target = speed / 350.0f;
        if (target > 1.0f) target = 1.0f;
        break;
    }
    case 2: {
        value = reinterpret_cast<unsigned char *>(car)[13];
        if (value <= 0) value = 7;
        target = value * 0.1f;
        break;
    }
    }
    state = 0;
    progress = 0.0f;
    enabled = 0;
}

void CircleGauge::onUpdate() {
    Item::onUpdate();
    switch (state) {
    case 0:
        state += 1;
    case 1:
        if (enabled == 0) {
            progress = 0.0f;
            state += 1;
        }
        break;
    case 2:
        progress += 0.04f;
        if (progress >= 1.0f) {
            progress = 1.0f;
            state += 1;
        }
        break;
    case 3:
        progress -= 0.02f;
        if (progress < target) {
            progress = target;
            state += 1;
        }
        break;
    case 4:
        break;
    }
}

void CircleGauge::onDraw() {
    pglEnable(9);
    float a = startAngle - endAngle;
    float midAngle = a * 0.8f + endAngle;
    float progAngle = a * progress + endAngle;
    a *= scale;
    a += endAngle;
    pglPushMatrix();
    translateModel(getGlobalX(), getGlobalY(), 0.0f);
    scaleModel(m_scaleX + 4.0f, m_scaleY + 4.0f, 1.0f);
    const MenuColor *c0 = reinterpret_cast<const MenuColor *>(&m_colors[0]);
    drawRing(a - 8.0f, endAngle + 8.0f, 0.5f, c0->pack(m_alpha), c0->pack(m_alpha), 32);
    pglPopMatrix();
    if (progress > 0.0f) {
        pglPushMatrix();
        translateModel(getGlobalX(), getGlobalY(), 0.0f);
        scaleModel(m_scaleX, m_scaleY, 1.0f);
        if (midAngle < progAngle) {
            const MenuColor *c1 = reinterpret_cast<const MenuColor *>(&m_colors[1]);
            drawRing(progAngle, endAngle, 0.3f, c1->pack(m_alpha), c1->pack(m_alpha), 32);
        } else {
            const MenuColor *c1 = reinterpret_cast<const MenuColor *>(&m_colors[1]);
            drawRing(midAngle, endAngle, 0.3f, c1->pack(m_alpha), c1->pack(m_alpha), 32);
            const MenuColor *c2 = reinterpret_cast<const MenuColor *>(&m_colors[2]);
            drawRing(progAngle, midAngle, 0.3f, c2->pack(m_alpha), c2->pack(m_alpha), 32);
        }
        pglPopMatrix();
    }
    pglDisable(9);
}

} // namespace gt2k_menu
