#include "core/menu/raw_factory.h"

#include <string.h>
#include "core/menu/operator_base.h"
#include "core/menu/operator_list.h"

namespace gt2k_menu {

RawClassRegistry *RawClassRegistry::s_head = 0;

RawClassRegistry *RawClassRegistry::find(const char *name) {
    for (RawClassRegistry *node = s_head; node != 0; node = node->m_next) {
        if (strcmp(name, node->m_desc->name) == 0) {
            return node;
        }
    }
    return 0;
}

RawWindow *RawClassRegistry::create(const char *name, const RawWindowParam *param) {
    RawClassRegistry *node = find(name);
    if (node != 0) {
        return node->m_desc->createFn(param);
    }
    return 0;
}

RawClassRegistry::RawClassRegistry(const RawClassDesc *desc) {
    m_desc = desc;
    m_next = s_head;
    s_head = this;
}

RawClassRegistry::~RawClassRegistry() {}

} // namespace gt2k_menu
