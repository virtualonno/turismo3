#include "core/menu/operator_base.h"
#include "core/menu/operator_list.h"
#include "core/menu/car_goods_button_list.h"
#include "core/menu/free_agent.h"
#include "core/menu/garage_panel_entries.h"
#include "core/menu/labeled_button_list.h"
#include "core/menu/button_list_types.h"
#include "core/menu/smart_index_double_range.h"

extern void *findPageChildItem(unsigned int);

namespace gt2k_menu {

extern "C" ButtonList *createLabeledButtonList(ButtonLabelSource *owner, const ButtonListLayout *layout,
                                               Object *, int horizontal, int wrap, int resources,
                                               int start, int count, FormatLabel format) {
    const void *def = findPageChildItem(resources);
    if (!def)
        return 0;
    GaragePanelEntries entries(count);
    int id = owner->ids[0];
    for (int i = 0; i < count; ++i) {
        char label[128];
        format(label, sizeof(label), i);
        entries.setEntry(i, id, def, label);
    }
    float height = layout->h;
    float width = layout->w;
    float x = layout->x + width * 0.5f;
    float y = 448.0f - (layout->y + height * 0.5f);
    ButtonList *list = new ButtonList(horizontal, wrap, resources, x, y, width, height,
                                      static_cast<const char **>(entries.entries()), count, 4.0f, true, start,
                                      reinterpret_cast<int>(entries.layouts()));
    FreeAgent *agent = new FreeAgent(entries.image());
    agent->attachTo(list);
    return list;
}

} // namespace gt2k_menu
