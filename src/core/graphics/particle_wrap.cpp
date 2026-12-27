#include "ps2_hw.h"
#include "core/graphics/pgl_state.h"
#include "core/graphics/scene_emitter.h"

/* The remainder of offset over span, from zero up to span. VU0 truncates the
   quotient toward zero, so a negative offset moves up one span; a negative
   multiple of the span gives the span itself. */
inline float wrapOffset(float offset, float span) {
    u_long128 bits;
    float result;
    VU0_WRAP_PREP_SPAN(bits, span);
    VU0_WRAP_REMAINDER(bits, offset);
    if (offset < 0.0f)
        VU0_VADD(3, 3, 2);
    VU0_WRAP_READ_RESULT(bits, result);
    return result;
}

void drawWrappedParticle(const EmitterParticle *particle, const float *center, float width,
                         float height, float size) {
    float offset = particle->x - center[0];
    float x = center[0] + wrapOffset(offset, width) - width * 0.5f;
    offset = particle->z;
    offset -= center[2];
    float z = center[2] + wrapOffset(offset, width) - width * 0.5f;
    float span = height < width ? height : width;
    offset = particle->y - center[1];
    float y = center[1] + wrapOffset(offset, span) - span * 0.5f;
    drawEmitterSprite(x, y, z, size);
}
