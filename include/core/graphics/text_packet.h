#ifndef CORE_GRAPHICS_TEXT_PACKET_H
#define CORE_GRAPHICS_TEXT_PACKET_H

#include "core/graphics/pgl_packet.h"

// Four REGLIST entries per glyph: UV, XYZF3, UV, XYZF2.
#define SET_GLYPH_TAG(tag, count) do { \
        (tag)[0] = ((count) | 0x8000) | (0x8800L << 47); \
        (tag)[1] = 0x43c3; \
    } while (0)

#endif
