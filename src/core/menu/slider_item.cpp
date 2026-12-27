#include "core/menu/operator_base.h"
#include "core/menu/operator_list.h"
#include "core/menu/button_cell_type.h"
#include "core/menu/smart_index_double_range.h"
#include "core/menu/item_state.h"
#include "core/menu/slider_item.h"

unsigned int findPageItemResourceTexture(unsigned int param_0, unsigned int param_1);

namespace gt2k_menu {

float sliderThumbPos(int offset, int itemSize, int span, float centerPos, float trackSize);

SliderItem::SliderItem(int getRange, int param, const PageResources *res, const ItemDef *def, const ItemTextureArg *tex)
    : Item(0, 0),
      m_getRange(reinterpret_cast<void (*)(void *, int *, int *, int *)>(getRange)),
      m_param(reinterpret_cast<void *>(param)),
      m_pinch(0, 0) {
    reinterpret_cast<ItemState *>(this)->setResource(def, tex);
    ResourceChild *pinch = res->hiddenChild("pinch");
    if (pinch) {
        const ItemTextureArg *pinchTex = reinterpret_cast<const ItemTextureArg *>(
            findPageItemResourceTexture(reinterpret_cast<unsigned int>(res), reinterpret_cast<unsigned int>(pinch)));
        reinterpret_cast<ItemState *>(&m_pinch)->setResource(reinterpret_cast<const ItemDef *>(pinch), pinchTex);
    }
}

void SliderItem::onDraw() {
    Item::onDraw();
    Item *pinch = &m_pinch;
    int minVal, maxVal, curVal;
    m_getRange(m_param, &minVal, &maxVal, &curVal);
    int itemW = static_cast<int>(pinch->m_scaleX);
    int pos = curVal - minVal;
    int span = maxVal - minVal;
    float thumbX = sliderThumbPos(pos, itemW, span, getGlobalX(), m_scaleX);
    m_pinch.m_posX.setPosition(thumbX);
    m_pinch.m_posY.setPosition(m_posY.position);
    pinch->Item::onDraw();
}

Item *createSliderItem(int param, const PageResources *res, int, const ItemDef *def, int getRange) {
    const ItemTextureArg *tex = reinterpret_cast<const ItemTextureArg *>(
        findPageItemResourceTexture(reinterpret_cast<unsigned int>(res), reinterpret_cast<unsigned int>(def)));
    SliderItem *item = new SliderItem(getRange, param, res, def, tex);
    return item;
}

} // namespace gt2k_menu
