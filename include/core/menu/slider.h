#ifndef GT3_CORE_MENU_SLIDER_H
#define GT3_CORE_MENU_SLIDER_H

#include "core/menu/car_goods_button_list.h"
#include "core/menu/slider_spec.h"
#include "core/menu/smart_index_double_range.h"

namespace gt2k_menu {

class Slider : public Button {
    int m_param;
    Item m_pinch, m_previous, m_fixed;
    SliderSpec m_spec;
    int m_span;
    bool m_showThumb;
    SmartIndexDoubleRange m_index;
    int m_defaultValue;
    virtual void onUpdate();
public:
    virtual ~Slider();
    Slider(ButtonList *owner, int horizontal, float offset, PageResources *resources,
           const char *name, const void *layout, int scrollable, int index,
           int param, const SliderSpec &spec);
    void hideThumb() { m_showThumb = false; }
};

} // namespace gt2k_menu

#endif
