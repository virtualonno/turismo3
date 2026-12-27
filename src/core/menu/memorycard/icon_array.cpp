#include "core/menu/item_state.h"
#include "core/menu/menu_color.h"
#include "core/menu/object.h"
#include "core/menu/page_resources.h"
#include "core/menu/operator_base.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#include "core/menu/operator_list.h"
#include "core/menu/smart_index_double_range.h"

namespace gt2k_menu {

class MemorycardIconSet {
    Item m_items[14];
    float m_x;
    float m_y;
    float m_width;
    float m_height;
    MenuColor m_color;

public:
    MemorycardIconSet(PageResources res);
    void draw(int index);
};

static const char *kIconNames[14] = {
    "icon_new",
    "icon_game",
    "icon_replay",
    "icon_best_replay",
    "icon_setting",
    "icon_other",
    "icon_ps1",
    "icon_damage",
    "icon_unknown",
    "icon_reading",
    "icon_license",
    "icon_demo",
    "icon_blank",
    "icon_cursor",
};

inline void copyColor(MenuColor *dst, float r, float g, float b, float a) {
    dst->r = r;
    dst->g = g;
    dst->b = b;
    dst->a = a;
}

MemorycardIconSet::MemorycardIconSet(PageResources res) {
    for (int i = 0; i < 14; ++i) {
        reinterpret_cast<ItemState *>(&m_items[i])->setResourceByName(kIconNames[i], &res);
    }
    float zero = 0.0f;
    m_y = zero;
    m_x = zero;
    m_height = 64.0f;
    m_width = 64.0f;
    m_color.a = 1.0f;
    m_color.b = 1.0f;
    m_color.g = 1.0f;
    m_color.r = 1.0f;
}

inline void setPosSize(Item &item, float x, float y, float w, float h) {
    item.m_posX.setPosition(x);
    item.m_posY.setPosition(y);
    item.m_scaleX = w;
    item.m_scaleY = h;
}

void MemorycardIconSet::draw(int index) {
    setPosSize(m_items[index], m_x, m_y, m_width, m_height);
    copyColor(reinterpret_cast<MenuColor *>(m_items[index].m_colors[0]), m_color.r, m_color.g, m_color.b, m_color.a);
    copyColor(reinterpret_cast<MenuColor *>(m_items[index].m_colors[1]), m_color.r, m_color.g, m_color.b, m_color.a);
    copyColor(reinterpret_cast<MenuColor *>(m_items[index].m_colors[2]), m_color.r, m_color.g, m_color.b, m_color.a);
    copyColor(reinterpret_cast<MenuColor *>(m_items[index].m_colors[3]), m_color.r, m_color.g, m_color.b, m_color.a);
    m_items[index].onDraw();
}

} // namespace gt2k_menu
