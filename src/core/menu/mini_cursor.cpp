#include "core/menu/operator_base.h"
#include "core/menu/operator_list.h"
#include "core/menu/menu_color.h"
#include "core/menu/mini_cursor.h"
#include "core/menu/smart_index_double_range.h"
#include "core/menu/arcade_item_owners.h"
#include "core/system/heap_operations.h"
#include "core/system/video_mode.h"

void *currentMenuHeapAddress();
extern "C" const void *findPageItemResourceTexture__FUiUi(const void *res, const void *def);

static const float BLINK_STEP = 1.0f / (VideoFrameRate / 4);

namespace gt2k_menu {

static inline void setBarColor(Item *bar, int corner, const MenuColor &color) {
    reinterpret_cast<MenuColor *>(bar->m_colors[corner])->copyFrom(&color);
}

static inline void setBarColorPacked(Item *bar, unsigned int rgba) {
    setBarColor(bar, 0, MenuColor(rgba));
    setBarColor(bar, 1, MenuColor(rgba));
    setBarColor(bar, 2, MenuColor(rgba));
    setBarColor(bar, 3, MenuColor(rgba));
}

static inline void placeBar(Item *bar, float x, float y) {
    bar->m_posX.setPosition(x);
    bar->m_posY.setPosition(y);
    bar->onDraw();
}

MiniCursor::MiniCursor(int data, SmartIndexT<int> *index)
    : Item(data, 0) {
    m_lastIndex = -1;
    m_index = index;
    m_cursorBar = 0;
    m_markBar = 0;
    m_spacing = 4.0f;
    m_extent = 16.0f;
    m_itemStride = 16.0f;
    m_blink = 1.0f;
    m_slotCount = index->getMax() - index->getMin();
    m_bars = static_cast<Item **>(pdistdAllocatorAllocate(currentMenuHeapAddress(), m_slotCount * sizeof(Item *), 16));
    for (int i = 0; i < m_slotCount; ++i) {
        m_bars[i] = 0;
    }
    m_slotValues = static_cast<void **>(pdistdAllocatorAllocate(currentMenuHeapAddress(), m_slotCount * sizeof(void *), 16));
    for (int i = 0; i < m_slotCount; ++i) {
        m_slotValues[i] = 0;
    }
}

MiniCursor::~MiniCursor() {
    if (m_slotValues) {
        pdistdAllocatorFree(currentMenuHeapAddress(), m_slotValues);
        m_slotValues = 0;
    }
    if (m_bars) {
        for (int i = 0; i < m_slotCount; ++i) {
            if (m_bars[i]) {
                delete m_bars[i];
                m_bars[i] = 0;
            }
        }
        pdistdAllocatorFree(currentMenuHeapAddress(), m_bars);
        m_bars = 0;
    }
    if (m_cursorBar) {
        delete m_cursorBar;
        m_cursorBar = 0;
    }
    if (m_markBar) {
        delete m_markBar;
        m_markBar = 0;
    }
}

void MiniCursor::setBar(int slot, const void *def, const void *res) {
    if (slot >= 0 && slot < m_slotCount) {
        delete m_bars[slot];
        const void *tex = findPageItemResourceTexture__FUiUi(res, def);
        m_bars[slot] = new Item(reinterpret_cast<int>(def), reinterpret_cast<int>(tex));
        m_extent = m_bars[slot]->m_scaleX;
        m_itemStride = m_bars[slot]->m_scaleY;
    }
}

void ItemSlotOwner::setItemA(const char *data, const void *arg) {
    delete itemA;
    itemA = new Item(data, arg);
}

void ItemSlotOwner::setItemB(const char *data, const void *arg) {
    delete itemB;
    itemB = new Item(data, arg);
}

void MiniCursor::setSlotValue(int slot, unsigned int value) {
    if (slot >= 0 && slot < m_slotCount)
        m_slotValues[slot] = reinterpret_cast<void *>(value);
}

float MiniCursor::totalExtent() const {
    return (m_extent + m_spacing) * m_index->getRange() - m_spacing;
}

float MiniCursor::cursorOffset() const {
    return m_index->getValue() * (m_extent + m_spacing);
}

float MiniCursor::remainingExtent() const {
    int count = m_index->getRange();
    int next = m_index->getValue() + 1;
    return (count - next) * (m_extent + m_spacing);
}

void MiniCursor::onUpdate() {
    Item::onUpdate();
    float viewWidth = m_scaleX;
    float total = totalExtent();
    float offset = cursorOffset();
    float rem = remainingExtent();
    float target;
    if (viewWidth < total) {
        float half = viewWidth * 0.5f;
        if (offset < half) {
            target = 0.0f;
        } else if (rem < half) {
            target = viewWidth - total;
        } else {
            target = half - (offset + m_extent * 0.5f);
        }
    } else {
        target = (viewWidth - total) * 0.5f;
    }
    target += (640.0f - m_scaleX) * 0.5f;
    if (m_index->isWrapped() != 0) {
        m_scroll.setPosition(target);
    } else {
        m_scroll.lerp(target, 0.3f);
    }
    m_blink -= BLINK_STEP;
    if (m_blink < 0.25f) {
        m_blink = 1.0f;
    }
    int cur = m_index->rawValue();
    if (m_lastIndex != cur) {
        m_lastIndex = cur;
        m_blink = 1.0f;
    }
}

void MiniCursor::onDraw() {
    Item::onDraw();

    for (int i = 0; i < m_slotCount; ++i) {
        if (m_bars[i]) {
            m_bars[i]->m_alpha = m_alpha;
        }
    }
    if (m_cursorBar) {
        m_cursorBar->m_alpha = m_alpha;
    }
    if (m_markBar) {
        m_markBar->m_alpha = m_alpha;
    }

    float x = m_scroll.getPosition();
    float y = m_posY.getPosition();
    Transitive *ref = m_anchor;
    if (ref) {
        y += ref->m_posY.getPosition();
    }

    float cursorX = 0.0f;
    float curX = x;
    for (int i = m_index->getMin(); i < m_index->getMax(); ++i) {
        if (!m_index->isValid(i)) {
            continue;
        }
        float itemX = m_extent * 0.5f + curX;
        if (i == m_index->rawValue()) {
            cursorX = itemX;
        }
        if (m_bars[i] != 0) {
            Item *&bar = m_bars[i];
            if (!m_slotValues[i] || m_markBar) {
                if (i == m_index->rawValue()) {
                    MenuColor c;
                    c.a = 0.502f;
                    c.r = m_blink;
                    c.g = m_blink;
                    c.b = m_blink;
                    setBarColorPacked(bar, c.pack(1.0f));
                } else {
                    setBarColorPacked(bar, 0x80808080);
                }
            } else if (i == m_index->rawValue()) {
                setBarColorPacked(bar, 0x80000080);
            } else {
                setBarColorPacked(bar, 0x80000040);
            }
        }

        float half = m_extent * 0.5f;
        if (itemX + half >= 0.0f && itemX - half < 640.0f) {
            if (m_bars[i]) {
                placeBar(m_bars[i], itemX, y);
            }
            if (m_slotValues[i] && m_markBar) {
                placeBar(m_markBar, itemX, y);
            }
        }
        curX += m_extent;
        curX += m_spacing;
    }

    if (m_cursorBar) {
        m_cursorBar->m_posX.setPosition(cursorX);
        m_cursorBar->m_transitiveFlag |= 0x11;
        m_cursorBar->m_posY.setPosition(y);
        m_cursorBar->onDraw();
    }
}

} // namespace gt2k_menu
