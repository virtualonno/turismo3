#include "core/menu/memorycard/input_text_table.h"
#include "core/menu/operator_base.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#include "core/menu/smart_index_double_range.h"
#include "core/menu/operator_list.h"

void createNameEntryInputText(int, const char *name, int, const gt2k_menu::PageResources *resources);

namespace gt2k_menu {

NamedEntry<InputTextFactory> g_memorycardInputFactories[1] = {
    NamedEntry<InputTextFactory>("input_text", createNameEntryInputText),
};
int memorycardInputFactoryCount =
    sizeof(g_memorycardInputFactories) / sizeof(g_memorycardInputFactories[0]);

} // namespace gt2k_menu
