#ifndef GT3_CORE_MENU_LABELED_BUTTON_LIST_H
#define GT3_CORE_MENU_LABELED_BUTTON_LIST_H

namespace gt2k_menu {

class ButtonList;
class Object;
struct ButtonListLayout;

struct ButtonLabelSource {
    unsigned char pad[0x108];
    const int *ids;
};

typedef void (*FormatLabel)(char *out, int size, int index);

extern "C" ButtonList *createLabeledButtonList(ButtonLabelSource *owner, const ButtonListLayout *layout,
                                               Object *parent, int horizontal, int wrap, int resources,
                                               int start, int count, FormatLabel format);

} // namespace gt2k_menu

#endif
