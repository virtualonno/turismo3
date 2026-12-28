#include "core/menu/operator_base.h"
#include "core/menu/operator_list.h"
#include "core/menu/pointer.h"

namespace gt2k_menu {

Pointer::Pointer(const void *data, const void *arg)
    : Item(reinterpret_cast<int>(data), reinterpret_cast<int>(arg)),
      targetX(320.0f),
      targetY(224.0f),
      zoom(1.0f),
      centerX(320.0f),
      centerY(224.0f) {
    m_posX.setPosition(targetX);
    m_posY.setPosition(targetY);
    project();
}

void Pointer::setView(float scale, float x, float y) {
    zoom = scale;
    centerX = x;
    centerY = y;
}

void Pointer::project() {
    float dx = 320.0f / zoom - centerX;
    float dy = 224.0f / zoom - centerY;
    screenX = (m_posX.position + dx) * zoom + m_scaleX * 0.5f;
    screenY = (m_posY.position + dy) * zoom + m_scaleY * 0.5f;
}

void Pointer::onUpdate() {
    Item::onUpdate();
    m_posX.lerp(targetX, 0.3f);
    m_posY.lerp(targetY, 0.3f);
    project();
}

void Pointer::onDraw() {
    MenuSpring &sx = m_posX;
    MenuSpring &sy = m_posY;
    float oldX = sx.position;
    float oldY = sy.position;
    sx.setPosition(screenX);
    sy.setPosition(screenY);
    Item::onDraw();
    sx.setPosition(oldX);
    sy.setPosition(oldY);
}

} // namespace gt2k_menu

struct PointerTargetView {
    unsigned char itemBase[276];
    float targetX;
    float targetY;
};

float pointerTargetY(unsigned int pointer) {
    return reinterpret_cast<PointerTargetView *>(pointer)->targetY;
}

float pointerTargetX(unsigned int pointer) {
    return reinterpret_cast<PointerTargetView *>(pointer)->targetX;
}

namespace gt2k_menu {

void Pointer::setTarget(float x, float y) {
    targetX = x;
    targetY = y;
}

void Pointer::setPosition(float x, float y) {
    m_posX.setPosition(x);
    m_posY.setPosition(y);
    targetX = x;
    targetY = y;
}

} // namespace gt2k_menu

extern const unsigned int decideEffectCommandsData[84] __asm__("_9gt2k_menu$decideEffectCommands");
const unsigned int decideEffectCommandsData[84] __attribute__((aligned(16))) = {
    0x00000012u, 0x00000000u, 0x00000000u, 0x00000000u,
    0x3f800000u, 0x3f800000u, 0x3f800000u, 0x00000000u,
    0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
    0x00000016u, 0x00000000u, 0x00000002u, 0x00000000u,
    0x00000000u, 0x00000000u, 0x00000000u, 0x41000000u,
    0x3d4ccccdu, 0x00000000u, 0x00000000u, 0x00000001u,
    0x00000016u, 0x00000001u, 0x00000003u, 0x00000000u,
    0x00000000u, 0x00000000u, 0x00000000u, 0x40800000u,
    0x3dcccccdu, 0x00000000u, 0x00000000u, 0x00000001u,
    0x00000016u, 0x00000000u, 0x00000002u, 0x00000000u,
    0x00000000u, 0x00000000u, 0x00000000u, 0xc0800000u,
    0x3dcccccdu, 0x00000000u, 0x00000000u, 0x00000001u,
    0x00000016u, 0x00000001u, 0x00000003u, 0x00000000u,
    0x00000000u, 0x00000000u, 0x00000000u, 0xc0800000u,
    0x3dcccccdu, 0x00000000u, 0x00000000u, 0x00000001u,
    0x00000020u, 0x00000000u, 0x00000000u, 0x00000000u,
    0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
    0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
    0x00000006u, 0x00000000u, 0x00000000u, 0x00000000u,
    0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
    0x00000000u, 0x00000000u, 0x00000000u, 0x00000001u,
};
