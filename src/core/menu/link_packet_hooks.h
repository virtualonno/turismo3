#ifndef GT3_CORE_MENU_LINK_PACKET_HOOKS_H
#define GT3_CORE_MENU_LINK_PACKET_HOOKS_H

#include "core/system/link_protocol.h"

static inline void finishLinkPacket(void *port) { finishPacket(port); }
static inline void finishLinkInput(pdi1394 *port) { finishInput(port); }

#endif
