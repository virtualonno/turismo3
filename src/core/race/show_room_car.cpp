#include "core/race/race_entry.h"
#include "core/race/show_room_car.h"
#include "core/race/race_units.h"
#include "core/garage/parameter_database.h"
#include "gt3/edition.h"

extern "C" void constructCarEquipments(void *equipment);
extern "C" void destroyCarEquipments(void *equipments, int flags);

struct ShowRoomEquipment : EntryCarSpec {
    ShowRoomEquipment() { constructCarEquipments(this); }
    ~ShowRoomEquipment() { destroyCarEquipments(this, 2); }
};

void ShowRoomCar::setup(CarEquipments *car, EngineCondition *condition) {
    EngineCondition standard;
    if (!condition) {
        condition = &standard;
    }
    spec.load(car, 0, 0, 0, "ShowRoomCar::SetupShowRoomCar()");
    params.configure(&spec, 0, 0, &singlePlayerLimits, condition);
    params.engine.buildGraph(&graph, condition);
}

int ShowRoomCar::setup(const char *name) {
    ShowRoomEquipment equipment;
    EngineCondition condition;
    copyDatabaseView(equipment.database, &g_regulationDatabase);
    if (!equipment.setCarId(carDatabaseKey(name))) return 0;
    setup(reinterpret_cast<CarEquipments *>(&equipment), &condition);
    return 1;
}

float ShowRoomCar::maxSteer() {
    return params.maxSteerRad;
}

float ShowRoomCar::lowerLimit(int wheel) {
    SuspensionParams *axle = &params.suspension[wheel >> 1];
    return axle->lowerLimit - axle->referenceHeight;
}

float ShowRoomCar::upperLimit(int wheel) {
    SuspensionParams *axle = &params.suspension[wheel >> 1];
    return axle->upperLimit - axle->referenceHeight;
}

float ShowRoomCar::rideHeight(int wheel, float steer, float travel) {
    SuspensionParams *axle = &params.suspension[wheel >> 1];
    return axle->restHeight - axle->referenceHeight - travel;
}

float ShowRoomCar::wheelX(int wheel, float steer, float travel) {
    return params.wheelX(wheel, steer, travel);
}

float ShowRoomCar::wheelZ(int wheel, float steer, float travel) {
    float z = params.wheelbase * 0.5f;
    if ((wheel >> 1) == 0) {
        z = -z;
    }
    return z;
}

float ShowRoomCar::wheelToe(int wheel, float steer, float travel) {
    return params.wheelToe(wheel, steer, travel);
}

float ShowRoomCar::wheelCamber(int wheel, float steer, float travel) {
    return params.wheelCamber(wheel, steer, travel);
}

unsigned int ShowRoomCar::driveLayout() {
    unsigned int layouts[] = {
        ('F' << 8) | 'R', ('F' << 8) | 'F', ('4' << 16) | ('W' << 8) | 'D',
        ('M' << 8) | 'R', ('R' << 8) | 'R'
    };
    return layouts[spec.driveLayout];
}

int ShowRoomCar::peakPower(int *rpm, int mode, int rated) {
#if GT3_CONVERTED_UNITS
    int value = spec.ratedPower;
    if (rated && value) {
        *rpm = spec.powerRpmHundreds * 100;
        return (int)(raceUnits.power(value) + 0.1f);
    }
#else
    if (rated && spec.ratedPower) {
        *rpm = spec.powerRpmHundreds * 100;
        return spec.ratedPower;
    }
#endif
    *rpm = graph.peakPowerRpm;
#if GT3_CONVERTED_UNITS
    return (int)raceUnits.power(graph.peakPower);
#else
    return (int)graph.peakPower;
#endif
}

int ShowRoomCar::peakTorque(int *rpm, int mode, int rated) {
#if GT3_CONVERTED_UNITS
    int value = spec.ratedTorque;
    if (rated && value) {
        *rpm = spec.torqueRpmHundreds * 100;
        return (int)(raceUnits.torque(value) + 0.1f);
    }
#else
    if (rated && spec.ratedTorque) {
        *rpm = spec.torqueRpmHundreds * 100;
        return spec.ratedTorque;
    }
#endif
    *rpm = graph.peakTorqueRpm;
#if GT3_CONVERTED_UNITS
    return (int)raceUnits.power(graph.peakTorque * 10.0f);
#else
    return (int)(graph.peakTorque * 10.0f);
#endif
}

int ShowRoomCar::topSpeed(int mode, int rated) {
    if (rated && spec.ratedSpeed) {
        return spec.ratedSpeed;
    }
    return (int)(params.topSpeed * 3.6f);
}

int ShowRoomCar::caster(unsigned char *low, unsigned char *high) {
    *low = 0;
    *high = 90;
    return spec.casterAngle;
}

int ShowRoomCar::toe(int wheel, signed char *low, signed char *high) {
    *low = -100;
    *high = 100;
    return spec.toe[wheel >> 1];
}

int ShowRoomCar::camber(int wheel, unsigned char *low, unsigned char *high) {
    *low = 0;
    *high = 100;
    return spec.camber[wheel >> 1];
}

int ShowRoomCar::wheelOffset(int wheel, signed char *low, signed char *high) {
    *low = -100;
    *high = 100;
    return spec.wheelOffset[wheel >> 1];
}

int ShowRoomCar::height(int wheel, unsigned char *low, unsigned char *high) {
    *low = 0;
    *high = spec.heightLimit[wheel >> 1];
    return spec.height[wheel >> 1];
}

void ShowRoomCar::setCaster(int value) {
    spec.casterAngle = value;
}

void ShowRoomCar::setToe(int wheel, int value) {
    spec.toe[wheel >> 1] = value;
}

void ShowRoomCar::setCamber(int wheel, int value) {
    spec.camber[wheel >> 1] = value;
}

void ShowRoomCar::setWheelOffset(int wheel, int value) {
    spec.wheelOffset[wheel >> 1] = value;
}

void ShowRoomCar::setHeight(int wheel, int value) {
    spec.height[wheel >> 1] = value;
}

void ShowRoomCar::refresh() {
    EngineCondition standard;
    params.configure(&spec, 0, 0, &singlePlayerLimits, &standard);
}
