#include "core/race/car_physics.h"
#include "core/race/race_units.h"

float ValuateAutomobilePerformance(CarEquipments *car) {
    CarEngineSpec spec;
    CarParamsSub params;
    EngineGraph graph;
    EngineCondition condition;
    spec.load(car, 0, 0, 0, "ValuateAutomobilePerformance()");
    params.configure(&spec, 0, 0, &singlePlayerLimits, &condition);
    params.engine.buildGraph(&graph, &condition);
    return params.mass * 300.0f / (graph.peakPower * graph.peakPower);
}

void CarParamsSub::selectMeterScale(int *unit, int *speed, int *shift, int *rpm) {
    *unit = raceUnits.distanceUnit;
    int steps = (int)(topSpeed * 1.1f / 22.222223f) + 1;
    if (steps < 2) {
        steps = 2;
    } else if (steps > 4) {
        steps = 4;
    }
    if (*unit == 0) {
        *speed = steps * 80;
    } else {
        *speed = steps * 50;
    }
    *shift = transmission.shiftRpm;
    *rpm = (engine.revLimit + 1500) / 1000 * 1000;
}

void CarPhysics::selectMeterScale(int *unit, int *speed, int *shift, int *rpm) {
    params.selectMeterScale(unit, speed, shift, rpm);
}

void SelectMeterScale(CarEquipments *car, int *unit, int *speed, int *shift, int *rpm) {
    CarEngineSpec spec;
    CarParamsSub params;
    EngineCondition condition;
    spec.load(car, 0, 0, 0, "SelectMeterScale()");
    params.configure(&spec, 0, 0, &singlePlayerLimits, &condition);
    params.selectMeterScale(unit, speed, shift, rpm);
}
