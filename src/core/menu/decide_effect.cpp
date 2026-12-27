#include "core/graphics/pgl.h"
#include "core/hud/hud_texture.h"
#include "core/menu/menu_color.h"
#include "core/menu/operator_base.h"
#include "core/menu/operator_list.h"
#include "core/menu/pointer.h"

extern "C" void startTransitiveScript(void *self, const void *cmd);

namespace gt2k_menu {

DecideEffect::DecideEffect(int *done, float x, float y, float w, float h) {
    m_posX.setPosition(x);
    m_posY.setPosition(y);
    m_scaleX = w;
    m_scaleY = h;
    finished = done;
    *done = 0;
    zoom = 0;
    centerX = 0;
    centerY = 0;
    *reinterpret_cast<float *>(reinterpret_cast<char *>(this) + 0x18) = 100000.0f;
    startTransitiveScript(this, decideEffectCommands);
}

void DecideEffect::onUpdate() {
    Transitive::onUpdate();
}

void DecideEffect::bindView(const float *scale, const float *x, const float *y) {
    zoom = scale;
    centerX = x;
    centerY = y;
}

void DecideEffect::finish() {
    *finished = 1;
}

void DecideEffect::onDraw() {
    float *verts = allocateHudVertices(5);
    unsigned int *cols = reinterpret_cast<unsigned int *>(allocateHudVertices(2));
    float cx;
    float cy;
    float w;
    float h;
    if (zoom && centerX && centerY) {
        float z = *zoom;
        cx = (m_posX.position + (320.0f / z - *centerX)) * z;
        cy = (m_posY.position + (224.0f / z - *centerY)) * z;
        w = m_scaleX * z;
        h = m_scaleY * z;
    } else {
        cx = m_posX.position;
        cy = m_posY.position;
        w = m_scaleX;
        h = m_scaleY;
    }
    float hw = w * 0.5f;
    float hh = h * 0.5f;
    verts[0] = cx - hw; verts[1] = cy - hh; verts[2] = 0.0f;
    verts[3] = cx - hw; verts[4] = cy + hh; verts[5] = 0.0f;
    verts[6] = cx;      verts[7] = cy - hh; verts[8] = 0.0f;
    verts[9] = cx;      verts[10] = cy + hh; verts[11] = 0.0f;
    verts[12] = cx + hw; verts[13] = cy - hh; verts[14] = 0.0f;
    verts[15] = cx + hw; verts[16] = cy + hh; verts[17] = 0.0f;
    const MenuColor *c0 = reinterpret_cast<const MenuColor *>(&m_colors[0]);
    const MenuColor *c1 = reinterpret_cast<const MenuColor *>(&m_colors[1]);
    cols[0] = c1->pack(1.0f);
    cols[1] = c1->pack(1.0f);
    cols[2] = c0->pack(1.0f);
    cols[3] = c0->pack(1.0f);
    cols[4] = c1->pack(1.0f);
    cols[5] = c1->pack(1.0f);
    pglEnable(6);
    pglAlphaFunc(72, 1.0f);
    submitHudStrip(verts, 0, cols, 0, 6);
}

} // namespace gt2k_menu
