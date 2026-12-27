#ifndef CORE_GRAPHICS_PGL_BUFFER_H
#define CORE_GRAPHICS_PGL_BUFFER_H

#include "core/graphics/pgl.h"

extern "C" {
void setGraphOffset(float x, float y);
/* Clears the buffers named by PglClearBits. */
void setHudDrawMode(int mask);
/* The depth and fog coefficient of the two-dimensional shapes that follow. */
void setHudFade(int depth, unsigned int fade);
void pglBlendBuffers(int mode, float factor);
}

#endif
