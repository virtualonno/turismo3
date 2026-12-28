#include "core/race/engine_params.h"
#include <string.h>

struct EquipmentRecords {
    unsigned long carId;
    unsigned char colorData[16];
    unsigned long keys[27];
    unsigned char tuning[224];
    void *tables;
    const char *strings;
};

int hasAeroType(const EquipmentRecords *car);
extern "C" unsigned long findEquipmentStageKey(void *car, int table, int stage);
extern "C" void buildEntryCarEngineSpec(void *equipment, void *spec);

void CarEngineSpec::load(CarEquipments *car, int option, int raceMode, int flags, const char *) {
    memset(this, 0, sizeof(*this));
    if (flags) {
        int stage = -1;
        if (raceMode == 2)
            stage = 12;
        else if (raceMode != 1 && option)
            stage = 11;
        if (stage != -1) {
            EquipmentRecords *equipment = reinterpret_cast<EquipmentRecords *>(car);
            unsigned long key = findEquipmentStageKey(car, 28, stage);
            if (key)
                equipment->keys[8] = key;
            key = findEquipmentStageKey(car, 29, stage);
            if (key)
                equipment->keys[9] = key;
        }
    }
    buildEntryCarEngineSpec(car, this);
    if (!frontAxleMm)
        frontAxleMm = wheelbaseMm / 2;
    if (!rearAxleMm)
        rearAxleMm = wheelbaseMm / 2;
    hasAero = hasAeroType(reinterpret_cast<EquipmentRecords *>(car));
    mode = 2;
    unsigned char x[6] = {0, 32, 76, 112, 166, 255};
    unsigned char y[6] = {255, 202, 138, 94, 62, 47};
    if (!tireCurve[1].count) {
        tireCurve[1].count = 6;
        memcpy(tireCurve[1].x, x, sizeof(x));
        memcpy(tireCurve[1].y, y, sizeof(y));
    }
    // The first curve uses its final abscissa, not its count, as the presence check.
    if (!tireCurve[0].x[5]) {
        tireCurve[0].count = 6;
        memcpy(tireCurve[0].x, x, sizeof(x));
        memcpy(tireCurve[0].y, y, sizeof(y));
    }
    if (raceMode == 2) {
        tractionSlipSlopeRaw = 0;
        tractionSlipThresholdRaw = 0;
        tractionGainRaw = 0;
        driveFlags = 0;
        brakeRateRaw = 0;
        brakeThresholdRaw = 0;
        brakeCutScaleRaw = 0;
        throttleRateRaw = 0;
        throttleThresholdRaw = 0;
        throttleCutScaleRaw = 0;
    }
    if (!downforceOffsetRaw[0])
        downforceOffsetRaw[0] = 100;
    if (!downforceOffsetRaw[1])
        downforceOffsetRaw[1] = 100;
    if (tractionGripScaleRaw == 100)
        tractionGainRaw = 0;
    enabled = 1;

    unsigned char indices[16] = {0, 0, 1, 1, 1, 1, 2, 0, 0, 0, 0, 0, 2, 2, 2, 2};
    unsigned char *dst = surfaceIndex;
    unsigned char *src = indices;
    for (int i = 16; i--;)
        *dst++ = *src++;

    TireSurfaceSpec *base = surfaces;
    if (!base->response[12]) base->response[12] = base->response[0];
    if (!base->response[13]) base->response[13] = base->response[1];
    if (!base->response[14]) base->response[14] = base->response[9];
    for (unsigned i = 0; i < 6; ++i) {
        TireSurfaceSpec *s = &surfaces[i];
        if (!s->angle)
            s->angle = 45;
        unsigned j;
        if (!s->curve.count) {
            static unsigned char surfaceCurveX[6] __asm__("surfaceCurveX") = {0, 31, 62, 105, 165, 255};
            static unsigned char surfaceCurveY[6] __asm__("surfaceCurveY") = {0, 28, 61, 114, 180, 196};
            s->curve.count = 6;
            for (j = 0; j < 6; ++j) {
                s->curve.x[j] = surfaceCurveX[j];
                s->curve.y[j] = surfaceCurveY[j];
            }
        }
        for (j = 0; j < 16; ++j) {
            if (!s->response[j])
                s->response[j] = surfaces[0].response[j];
        }
    }
}
