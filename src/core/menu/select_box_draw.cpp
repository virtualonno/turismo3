#include "core/graphics/pgl.h"
#include "core/hud/hud_texture.h"
#include "core/menu/menu_color.h"
#include "core/menu/operator_base.h"
#include "core/menu/operator_list.h"
#include "core/menu/select_box.h"
#include "core/menu/smart_index_double_range.h"

namespace gt2k_menu {

extern void clipBoxCentered(float cx, float cy, float w, float h);
extern void restoreClip();

SelectBox::SelectBox(const char *name, SmartIndexT<int> *index, const unsigned int *colors, const void *res)
    : Item(name, res),
      m_index(index),
      m_scroll(),
      m_gap(2.0f),
      m_arrowUp("arrow_up", res),
      m_arrowDown("arrow_down", res),
      m_locked(0),
      m_hideUp(1),
      m_hideDown(1) {
    MenuSpring &scroll = m_scroll;
    for (int i = 0; i < 64; i++) {
        if (i < m_index->getRange()) {
            m_itemColors[i] = colors[i];
        } else {
            m_itemColors[i] = 0x08000000;
        }
    }
    scroll.position = static_cast<float>(m_index->rawValue());
}

void SelectBox::onUpdate() {
    Item::onUpdate();
    m_scroll.lerp(static_cast<float>(m_index->m_value), 0.3f);
    m_arrowUp.Item::onUpdate();
    m_arrowDown.Item::onUpdate();
    if (m_locked == 0) {
        SmartIndexT<int> *d = m_index;
        int can = d->m_clamp;
        m_hideUp = (can == 1 && d->m_value <= d->m_min);
        m_hideDown = (can == 1 && d->m_value + 1 >= d->m_max);
    }
}

void SelectBox::onDraw() {
    pglAlphaFunc(68, 1.0f);
    int count = m_index->getRange();
    float gx = getGlobalX();
    float gy = getGlobalY();
    float pitch = m_scaleY + m_gap;
    float top = gy - pitch * m_scroll.position;
    clipBoxCentered(320.0f, gy, 640.0f, m_scaleY + 2.0f);
    int i;
    for (i = 0; i < count; i++) {
        float y = top + static_cast<float>(i) * (m_scaleY + m_gap);
        float *vtx = allocateHudVertices(3);
        corners(reinterpret_cast<BoxVertex *>(vtx), gx, y);
        MenuColor color((m_itemColors[i] & 0x00ffffff) | 0x80000000);
        pglColor(color.pack(m_alpha));
        submitHudStrip(vtx, 0, 0, 0, 4);
    }
    float clipH = (m_scaleY + m_gap) * 7.0f;
    clipBoxCentered(320.0f, gy + (m_scaleY + m_gap) * 2.0f, 640.0f, clipH);
    for (i = 0; i < count; i++) {
        float y = top + static_cast<float>(i) * (m_scaleY + m_gap);
        float *vtx = allocateHudVertices(8);
        border(reinterpret_cast<BoxVertex *>(vtx), gx, y);
        const MenuColor *borderColor = reinterpret_cast<const MenuColor *>(m_colors[0]);
        pglColor(borderColor->pack(m_alpha));
        submitHudStrip(vtx, 0, 0, 0, 10);
    }
    restoreClip();
    if (m_hideUp == 0) {
        m_arrowUp.m_posX.setPosition(gx);
        m_arrowUp.m_posY.setPosition(gy - m_scaleY - m_gap);
        Item &arrow = m_arrowUp;
        arrow.m_alpha = m_alpha;
        arrow.Item::onDraw();
    }
    if (m_hideDown == 0) {
        m_arrowDown.m_posX.setPosition(gx);
        m_arrowDown.m_posY.setPosition(gy + m_scaleY + m_gap);
        Item &arrow = m_arrowDown;
        arrow.m_alpha = m_alpha;
        arrow.Item::onDraw();
    }
}

void SelectBox::corners(BoxVertex *vertices, float x, float y) const {
    vertices[0].x = x - m_scaleX * 0.5f;
    vertices[0].y = y - m_scaleY * 0.5f;
    vertices[0].z = 0.0f;
    vertices[1].x = x + m_scaleX * 0.5f;
    vertices[1].y = y - m_scaleY * 0.5f;
    vertices[1].z = 0.0f;
    vertices[2].x = x - m_scaleX * 0.5f;
    vertices[2].y = y + m_scaleY * 0.5f;
    vertices[2].z = 0.0f;
    vertices[3].x = x + m_scaleX * 0.5f;
    vertices[3].y = y + m_scaleY * 0.5f;
    vertices[3].z = 0.0f;
}

void SelectBox::border(BoxVertex *vertices, float x, float y) const {
    vertices[0].x = x - m_scaleX * 0.5f;
    vertices[0].y = y - m_scaleY * 0.5f;
    vertices[0].z = 0.0f;
    vertices[1].x = x - m_scaleX * 0.5f + 1.0f;
    vertices[1].y = y - m_scaleY * 0.5f + 1.0f;
    vertices[1].z = 0.0f;

    vertices[2].x = x + m_scaleX * 0.5f;
    vertices[2].y = y - m_scaleY * 0.5f;
    vertices[2].z = 0.0f;
    vertices[3].x = x + m_scaleX * 0.5f - 1.0f;
    vertices[3].y = y - m_scaleY * 0.5f + 1.0f;
    vertices[3].z = 0.0f;

    vertices[4].x = x + m_scaleX * 0.5f;
    vertices[4].y = y + m_scaleY * 0.5f;
    vertices[4].z = 0.0f;
    vertices[5].x = x + m_scaleX * 0.5f - 1.0f;
    vertices[5].y = y + m_scaleY * 0.5f - 1.0f;
    vertices[5].z = 0.0f;

    vertices[6].x = x - m_scaleX * 0.5f;
    vertices[6].y = y + m_scaleY * 0.5f;
    vertices[6].z = 0.0f;
    vertices[7].x = x - m_scaleX * 0.5f + 1.0f;
    vertices[7].y = y + m_scaleY * 0.5f - 1.0f;
    vertices[7].z = 0.0f;

    vertices[8].x = x - m_scaleX * 0.5f;
    vertices[8].y = y - m_scaleY * 0.5f;
    vertices[8].z = 0.0f;
    vertices[9].x = x - m_scaleX * 0.5f + 1.0f;
    vertices[9].y = y - m_scaleY * 0.5f + 1.0f;
    vertices[9].z = 0.0f;
}

} // namespace gt2k_menu

struct ArcadeControlSlotView {
    unsigned char pad_0[1044];
    unsigned int field_414;
};

void arcadeControlSetSlot414(unsigned int param_0, unsigned int param_1) {
    reinterpret_cast<ArcadeControlSlotView *>(param_0)->field_414 = param_1;
    return;
}
