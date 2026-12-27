#ifndef GT3_CORE_MENU_MEMORYCARD_MENU_RESPONSE_H
#define GT3_CORE_MENU_MEMORYCARD_MENU_RESPONSE_H

namespace gt2k_menu {

/* What an item asks the menu that holds it to do, returned in one register. */
union MenuResponse {
    struct { int action, argument; } fields;
    long value;
    MenuResponse() {}
    MenuResponse(long v) { value = v; }
    MenuResponse(int action, int argument) {
        fields.action = action;
        fields.argument = argument;
    }
};

} // namespace gt2k_menu

#endif
