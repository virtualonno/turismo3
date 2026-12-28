#include "core/race/car_physics.h"

void initDraftParams();
float airDragSpeed[8] = {
    0.0f,
    4.0f * 0.2777778f,
    20.0f * 0.2777778f,
    58.0f * 0.2777778f,
    116.0f * 0.2777778f,
    200.0f * 0.2777778f,
    308.0f * 0.2777778f,
    400.0f * 0.2777778f,
};
float airDragValue[8] = {
    0.0f, 0.0f, 0.01f, 0.015f, 0.032f, 0.072f, 0.144f, 0.25f,
};
SplineTable airDragTable __attribute__((aligned(8), section(".data"))) = {
    8, { 0, 0 }, airDragSpeed, airDragValue
};
static unsigned int airDragTablePad __attribute__((section(".data"))) = 0;
// Per-surface air density / grip scale in kg/m^3, shared with the slipstream model.
float airDensity[16] __attribute__((aligned(8), section(".data"))) = { 0.0f };
// What each surface type does to a wheel that rolls over it; the surface set-up fills these in.
float bumpAmplitude[16] = { 0.0f };
float bumpFrequency[16] = { 0.0f };
signed char scaleBumps[16] = { 0 };
signed char bumpShape[16] = { 0 };

extern "C" void initRaceSurfaceBase(int) {
    initDraftParams();
    int i;
    int count = defaultCarOptions.airDragCount;
    for (i = 0; i < count; ++i) {
        airDragSpeed[i] = (defaultCarOptions.airDragSpeed[i] * 2) * 0.2777778f;
        airDragValue[i] = defaultCarOptions.airDragValue[i] * 0.001f;
    }
    airDragTable.initialize(count, airDragSpeed, airDragValue, 0, 0);
    const SurfaceTableOptions *surface = &defaultCarOptions.surface;
    // The three packed 16-byte rows hold period, then the two surface flags.
    const unsigned char *flags = reinterpret_cast<const unsigned char *>(&surface->flags) + 32;
    for (i = 0; i < 16; ++i) {
        airDensity[i] = surface->density[i] * 0.01f;
        bumpAmplitude[i] = surface->bumpAmplitudeRaw[i] * 0.001f;
        bumpFrequency[i] = 6.2831855f / (flags[i - 32] * 0.1f);
        scaleBumps[i] = flags[i - 16];
        bumpShape[i] = flags[i];
    }
}
