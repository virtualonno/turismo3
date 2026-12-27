#include "ps2_hw.h"
#include "loader/display_state.h"

namespace Display {

// GS A+D addresses in dirty-bit order. The two drawing contexts share
// values, but use distinct register numbers.
static unsigned char commonRegisters[] = {
    0x46, 0x44, 0x45, 0x3d, 0x49, 0x1a, 0x22, 0x3b, 0x1c, 0x3f
};
static unsigned char context1Registers[] = {
    0x4c, 0x18, 0x4a, 0x4e, 0x40, 0x42, 0x47, 0x08, 0x16, 0x14, 0x06, 0x34, 0x36
};
static unsigned char context2Registers[] = {
    0x4d, 0x19, 0x4b, 0x4f, 0x41, 0x43, 0x48, 0x09, 0x17, 0x15, 0x07, 0x35, 0x37
};

int Context::flushDirtyRegisters(RegisterWrite *out) {
    Register mask;
    RegisterWrite *p = out;
    Register active = dirty & enabled;
    if (!active)
        return 0;

    dirty &= ~active;
    changed |= active;

    mask = active >> 32;
    mask &= 0x3ff;
    if (mask)
        p = emitRegisterList(p, mask, commonRegisters, common);
    mask = active & 0x1fff;
    if (mask)
        p = emitRegisterList(p, mask, context1Registers, draw);
    mask = active >> 16;
    mask &= 0x1fff;
    if (mask)
        p = emitRegisterList(p, mask, context2Registers, draw);
    return p - out;
}

void Context::setMaterial(int face, int property, u_long128 value) {
    switch (property) {
    case 0: *(u_long128 *)&materials[face].ambient = value; break;
    case 1: *(u_long128 *)&materials[face].diffuse = value; break;
    case 2:
        *(u_long128 *)&materials[face].ambient = value;
        *(u_long128 *)&materials[face].diffuse = value;
        break;
    case 4: *(u_long128 *)&materials[face].specular = value; break;
    case 3: *(u_long128 *)&materials[face].emission = value; break;
    }
    lightDirty |= 4;
}

#define CLAMP(result, value, low, high)      \
    do {                                     \
        float bounded = (low);               \
        bounded = (value) >? bounded;        \
        (result) = bounded <? (high);        \
    } while (0)

// Set one material property of the chosen faces. The shininess arrives as a
// plain number and every other property as a packed colour.
void applyColorMaterial(int face, int property, unsigned int color) {
    Context *ctx = DISPLAY_CONTEXT;
    if (property == 11) {
        float value = color;
        float limit = 128.0f;
        float shininess;
        CLAMP(shininess, value, 0.0f, limit);
        int packed = packExponent(shininess);
        if (face & 1) {
            ctx->materials[0].shininess = shininess;
            ctx->materials[0].reserved[0] = 0;
            ctx->materials[0].packedShininess = packed;
        }
        if (face & 2) {
            ctx->materials[1].shininess = shininess;
            ctx->materials[1].packedShininess = packed;
            ctx->materials[1].reserved[0] = 0;
        }
        ctx->lightDirty |= 4;
        return;
    }

    u_long128 rgba;
    // Unpack the four bytes and normalize the channels by 255.
    VU0_UNPACK_RGBA_NORM255(rgba, color);
    // Both faces write slot zero.
    if (face & 1)
        ctx->setMaterial(0, property, rgba);
    if (face & 2)
        ctx->setMaterial(0, property, rgba);
}

} // namespace Display
