#define GT3_FREE_AGENT_OUT_OF_LINE
#include "core/menu/free_agent.h"
#include "core/system/heap_operations.h"
#include "core/system/virtual_slot.h"
#include "core/menu/menu_vtable_slots.h"

__asm__(
    ".comm __ti16RegurationResult,8,8\n"
    ".comm __tiQ29gt2k_menu8Operator,8,8\n");

void *currentMenuHeapAddress();

__asm__(".comm __tiQ29gt2k_menu9FreeAgent,12,8");

extern "C" {
void *rtti_tf_MenuObject(void) __asm__("__tfQ29gt2k_menu6Object");
extern int rtti_ti_MenuObject[2] __asm__("__tiQ29gt2k_menu6Object");
extern int rtti_ti_FreeAgent[3] __asm__("__tiQ29gt2k_menu9FreeAgent");

extern const char freeAgentName[];

void *rtti_tf_FreeAgent(void) __asm__("__tfQ29gt2k_menu9FreeAgent");

void slot___tfQ29gt2k_menu9FreeAgent() __asm__("__tfQ29gt2k_menu9FreeAgent");
void slot__$_Q29gt2k_menu9FreeAgent() __asm__("_$_Q29gt2k_menu9FreeAgent");
}

extern const VirtualSlot freeAgentVtable[] __asm__("_vt$Q29gt2k_menu9FreeAgent");
const VirtualSlot freeAgentVtable[] __attribute__((aligned(8))) = {
    VIRTUAL_SLOT(__tfQ29gt2k_menu9FreeAgent),
    VIRTUAL_SLOT(_$_Q29gt2k_menu9FreeAgent),
    VIRTUAL_SLOT(menuObjectOnUpdate),
    VIRTUAL_SLOT(menuObjectOnDraw),
    VIRTUAL_SLOT(onEvent__Q29gt2k_menu6Object),
    VIRTUAL_SLOT(onReserved__Q29gt2k_menu6Objecti),
};

extern "C" const char freeAgentName[] = "Q29gt2k_menu9FreeAgent";

namespace gt2k_menu {

FreeAgent::~FreeAgent() {
    if (m_data) {
        pdistdAllocatorFree(currentMenuHeapAddress(), m_data);
        m_data = 0;
    }
}

FreeAgent::FreeAgent(void *data) : m_data(data) {}

} // namespace gt2k_menu

extern "C" void *rtti_tf_FreeAgent(void) {
    if (!rtti_ti_FreeAgent[0]) {
        rtti_tf_MenuObject();
        __rtti_si(rtti_ti_FreeAgent, freeAgentName, rtti_ti_MenuObject);
    }
    return rtti_ti_FreeAgent;
}
