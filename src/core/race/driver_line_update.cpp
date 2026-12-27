#include "core/race/driver_line.h"
#include <new>
#include "core/system/unit_arena_64.h"

int selectDriverGear(CarPhysics *car, float speed);

extern "C" void evaluateDriverLine(DriverLine *);

void resetIndexPair(signed char *p) {
    p[0xac] = -1;
    p[0xad] = 0;
}

extern "C" void applyDriverLine(DriverLine *driver) {
    CarPhysics *car = driver->car;
    CarStateSub *state = &car->state;
    resetIndexPair((signed char *)driver);
    float speed;
    switch (driver->previousType) {
    case 3:
        speed = driver->speed;
        if (state->vx < speed) return;
        driver->forceGear = 1;
        break;
    case 4:
        speed = driver->speed < driver->previousSpeed ? driver->speed : driver->previousSpeed;
        if (state->vx < speed) return;
        driver->forceGear = 1;
        break;
    default:
        speed = driver->speed;
        if (state->vx < speed) return;
    }
    driver->gear = selectDriverGear(car, speed);
}

extern "C" {

void updateDriverLine(DriverLine *line) {
    evaluateDriverLine(line);
    applyDriverLine(line);
}

}
