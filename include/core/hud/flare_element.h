#ifndef GT3_CORE_HUD_FLARE_ELEMENT_H
#define GT3_CORE_HUD_FLARE_ELEMENT_H

#include "core/graphics/flare.h"

/* A flare placed on the course. The type is the layer that gives its look, and the phase
   sets its pulse apart from the others of that layer. */
struct FlareElement {
    int type;
    SceneVector position, direction;
    float phase;
};

#endif
