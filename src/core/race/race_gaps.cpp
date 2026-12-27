#include "core/race/dynamics_conductor.h"
#include "core/graphics/ee_math.h"
#include "core/race/car_physics.h"
#include <string.h>

struct CarSeparation {
    float forward, lateral, otherForward, otherLateral, distance;
};

unsigned long long carIsInactive(unsigned);
struct SlotFlags;
struct ProximitySectorFlags;
struct DriverControls;
void resetSlotFlags(SlotFlags *p);
void markProximitySector(ProximitySectorFlags *sector, float dist, float y, float x, float maxY, float minY, float maxX);
void raiseDriverCaution(DriverControls *driver, float distance, float speed);

void DynamicsConductor::setPairFlag(int a, int b, int flag) {
    pairFlags[a][b] = flag;
}

int DynamicsConductor::pairFlag(int a, int b) const {
    return pairFlags[a][b];
}

void clearConductorGapMetrics(unsigned int conductor) {
    memset(reinterpret_cast<DynamicsConductor *>(conductor)->pairFlags, 0, 64);
    return;
}

extern "C" int measureCarSeparation(CarSeparation *out, CarPhysics *first, CarPhysics *second) {
    CarStateSub *a = &first->state;
    CarStateSub *b = &second->state;
    if (carIsInactive((unsigned)first)) return 0;
    if (carIsInactive((unsigned)second)) return 0;
    if ((a->pitFlags & 0x10) != (b->pitFlags & 0x10)) return 0;
    float delta[3];
    int i;
    for (i = 0; i < 3; ++i) delta[i] = b->position[i] - a->position[i];
    out->distance = EeMath::sqrt(delta[0] * delta[0] + delta[1] * delta[1] + delta[2] * delta[2]);
    if (out->distance > 100.0f) return 0;
    float firstHeight = first->params.bodyHeight;
    float secondHeight = second->params.bodyHeight;
    if (delta[2] < -(secondHeight + 5.0f) || delta[2] > firstHeight + 5.0f) return 0;
    out->forward = out->lateral = out->otherForward = out->otherLateral = 0.0f;
    for (i = 0; i < 3; ++i) {
        out->forward += a->axes[0][i] * delta[i];
        out->lateral += a->axes[1][i] * delta[i];
        out->otherForward -= b->axes[0][i] * delta[i];
        out->otherLateral -= b->axes[1][i] * delta[i];
    }
    return 1;
}

int checkApproachingCar(CarPhysics *carA, CarPhysics *carB, float lon, float lat,
                        float *outGap, float *outClosing) {
    CarStateSub *stateB = &carB->state;
    CarParamsSub *paramsB = &carB->params;
    CarStateSub *stateA = &carA->state;
    float frontA = carA->params.axlePos[0];
    float widthA = carA->params.bodyWidth;
    float rearB = paramsB->axlePos[1];
    float widthB = paramsB->bodyWidth;
    *outGap = 0.0f;
    *outClosing = 0.0f;
    if (!stateA->driverKind && !stateA->pitState) {
        return 0;
    }
    float gap = (lon - rearB) - frontA;
    if (gap <= 0.0f) {
        return 0;
    }
    float halfW = (widthA + widthB) * 0.5f;
    if (lat > halfW || lat < -halfW) {
        return 0;
    }
    float closing = 0.0f;
    for (int i = 0; i < 3; ++i) {
        closing += stateA->axes[0][i] * (stateB->timeScale * stateB->velocity[i] - stateA->timeScale * stateA->velocity[i]);
    }
    if (closing >= 0.0f) {
        return 0;
    }
    *outGap = gap;
    *outClosing = -closing;
    return 1;
}

void DynamicsConductor::setPairDistance(int a, int b, float distance) {
    pairDistances[a][b] = distance;
}

float DynamicsConductor::pairDistance(int a, int b) const {
    return pairDistances[a][b];
}

void clearConductorSectorMetrics(unsigned int conductor) {
    memset(reinterpret_cast<DynamicsConductor *>(conductor)->pairDistances, 0, 256);
    return;
}

float draftStrength(CarPhysics *, CarPhysics *leader, float x, float y) {
    float speed = leader->state.vx;
    float width = leader->params.bodyWidth;
    float result = 0.0f;
    if (speed > 27.777779f && x < 0.0f && x > -speed && y > -width && y < width)
        result = (speed + x) / speed;
    return result;
}

int classifyRelativeCarZone(float dist, float y, float x, float maxY, float minY, float maxX) {
    if (dist > 50.0f) {
        return 0;
    }
    int code;
    if (y > maxY * 4.0f) {
        code = 6;
    } else if (y > maxY) {
        code = 5;
    } else if (y > 0.0f) {
        code = 4;
    } else if (y >= -minY) {
        code = 3;
    } else {
        code = 2;
        if (!(y >= -minY * 4.0f)) {
            code = 1;
        }
    }
    if (x < -maxX * 4.0f) {
        return code | 0x10;
    }
    if (x < -maxX) {
        return code | 0x20;
    }
    if (x < -maxX * 0.5f) {
        return code | 0x30;
    }
    if (x <= maxX * 0.5f) {
        return code | 0x40;
    }
    if (x <= maxX) {
        return code | 0x50;
    }
    if (x <= maxX * 4.0f) {
        return code | 0x60;
    }
    return code | 0x70;
}

void updateCarPairs(DynamicsConductor *race) {
    int i;
    for (i = 0; i < race->carCount; ++i) {
        resetSlotFlags((SlotFlags *)&race->carAt(i)->control);
    }
    for (i = 0; i < race->carCount; ++i) {
        for (int j = i + 1; j < race->carCount; ++j) {
            CarPhysics *a = race->carAt(i);
            CarPhysics *b = race->carAt(j);
            CarSeparation gap;
            if (!measureCarSeparation(&gap, a, b)) {
                race->setPairDistance(i, j, 0.0f);
                race->setPairDistance(j, i, 0.0f);
                race->setPairFlag(i, j, 0);
                race->setPairFlag(j, i, 0);
            } else {
                CarParamsSub *pa = &a->params, *pb = &b->params;
                CarControl *ca = &a->control, *cb = &b->control;
                float frontA = pa->axlePos[0], rearA = pa->axlePos[1];
                float frontB = pb->axlePos[0], rearB = pb->axlePos[1];
                float width = (pa->bodyWidth + pb->bodyWidth) * 0.5f;
                float ahead = frontA + rearB;
                float behind = rearA + frontB;
                markProximitySector((ProximitySectorFlags *)ca, gap.distance, gap.forward, gap.lateral, ahead, behind, width);
                markProximitySector((ProximitySectorFlags *)cb, gap.distance, gap.otherForward, gap.otherLateral, behind, ahead, width);
                race->setPairFlag(i, j, classifyRelativeCarZone(gap.distance, gap.forward, gap.lateral, ahead, behind, width));
                race->setPairFlag(j, i, classifyRelativeCarZone(gap.distance, gap.otherForward, gap.otherLateral, behind, ahead, width));
                if (gap.distance < 20.0f) {
                    float distance, speed;
                    if (checkApproachingCar(a, b, gap.forward, gap.lateral, &distance, &speed))
                        raiseDriverCaution((DriverControls *)ca, distance, speed);
                    if (checkApproachingCar(b, a, gap.otherForward, gap.otherLateral, &distance, &speed))
                        raiseDriverCaution((DriverControls *)cb, distance, speed);
                }
                race->setPairDistance(i, j, draftStrength(a, b, gap.otherForward, gap.otherLateral));
                race->setPairDistance(j, i, draftStrength(b, a, gap.forward, gap.lateral));
            }
        }
    }
    for (i = 0; i < race->carCount; ++i) {
        float draft = 0.0f;
        for (int j = 0; j < race->carCount; ++j) draft += race->pairDistance(i, j);
        if (draft > 1.0f) draft = 1.0f;
        race->carAt(i)->state.draftInput = draft;
    }
}
