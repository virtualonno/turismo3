#include "core/camera/menu_car_camera.h"
#include "core/menu/operator_base.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#include "core/menu/operator_list.h"
#include "core/menu/button_list_types.h"
#include "core/menu/smart_index_double_range.h"
#include "core/menu/car_goods_button_list.h"

namespace gt2k_menu {

TopButtonList::TopButtonList(int a, int b, int c,
                             const char **names, int count,
                             float cx, float cy, float w, float h,
                             int, int start)
    : ButtonList(a, b, c) {
    m_posX.setPosition(cx);
    m_posY.setPosition(cy);
    m_scaleX = w;
    m_scaleY = h;
    initButtonListItems(this, reinterpret_cast<int>(names), count, 0);
    initIndex();
    m_index.setValue(start);
}

Button *TopButtonList::createListButton(const void *layout, const char *name, float offset, int index) {
    TopButton *btn = new TopButton(this, m_horizontal, offset, m_resources, name,
                                   reinterpret_cast<const char *>(layout), m_scrollable, index);
    btn->attachTo(this);
    return btn;
}

float TopButtonList::scrollOffsetForCenter() {
    float totalDim;
    float before;
    float viewDim;
    if (!m_horizontal) {
        viewDim = m_scaleY;
        totalDim = totalHeight();
        before = heightBeforeSelected();
        heightFromSelected();
    } else {
        viewDim = m_scaleX;
        totalDim = totalWidth();
        before = widthBeforeSelected();
        widthFromSelected();
    }
    float result;
    if (viewDim < totalDim) {
        Button *sel = selection();
        float dim;
        if (sel) {
            if (!m_horizontal) {
                dim = sel->m_scaleY;
            } else {
                dim = sel->m_scaleX;
            }
        } else {
            dim = 0.0f;
        }
        result = viewDim * 0.5f - (before + dim * 0.5f);
    } else {
        result = 0.0f;
        if (m_horizontal) {
            result = (viewDim - totalDim) * 0.5f;
        }
    }
    return result - viewDim * 0.5f;
}

TopButton::TopButton(ButtonList *owner, int horizontal, float offset,
                     PageResources *resources, const void *layout,
                     const char *name, int scrollable, int index)
    : Button(owner, horizontal, offset, resources, layout, name, scrollable, index) {}

static inline float exactAbs(float value) {
    __asm__ volatile("abs.s %0, %1" : "=f"(value) : "f"(value));
    return value;
}

// Top menu buttons fade to transparent as they move away from the list center.
void TopButton::onDraw() {
    beginDraw();
    if (!clipped()) {
        float fade = exactAbs(m_drawY - m_owner->m_posY.getPosition()) / (m_scaleY * 1.8f);
        if (fade < 1.0f) {
            if (!m_pendingFade) m_alpha = 1.0f - fade;
            drawItem();
            drawOverlay();
        }
    }
    endDraw();
}

} // namespace gt2k_menu
