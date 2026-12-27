#ifndef GT3_CORE_MENU_MEMORYCARD_INPUT_TEXT_TABLE_H
#define GT3_CORE_MENU_MEMORYCARD_INPUT_TEXT_TABLE_H

#include "core/menu/named_entry.h"
#include "core/menu/page_resources.h"

namespace gt2k_menu {

typedef void (*InputTextFactory)(int, const char *, int, const PageResources *);

extern NamedEntry<InputTextFactory> g_memorycardInputFactories[];
extern int memorycardInputFactoryCount;

} // namespace gt2k_menu

#endif
