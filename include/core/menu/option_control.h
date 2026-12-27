#ifndef CORE_MENU_OPTION_CONTROL_H
#define CORE_MENU_OPTION_CONTROL_H

#include "core/menu/control_base.h"
#include "core/menu/render_base.h"
#include "gt3/edition.h"

namespace gt2k_menu {

class KeyConfigItem;

struct OptionValues {
#if GT3_SCREEN_POSITION_ADJUST
    // The European release adds the picture's position on the television.
    int setting[27];
#else
    int setting[25];
#endif
};

struct OptionControl : public ControlBase {
    RenderBase render;
    unsigned char secondPanel[0xb5c];
    // Key configuration items being edited. Each slot counts its bindings and is
    // cleared when the last one is released.
    KeyConfigItem* primary;
    int primaryDepth;
    KeyConfigItem* secondary;
    int secondaryDepth;
    int page;
    int selection;
    OptionValues values;
    unsigned char valuesTail[0x888 - sizeof(OptionValues)];

    OptionControl();
    virtual ~OptionControl();

    void init();
    void pushPrimary(KeyConfigItem* item);
    void popPrimary();
    void pushSecondary(KeyConfigItem* item);
    void popSecondary();
};

} // namespace gt2k_menu
#endif
