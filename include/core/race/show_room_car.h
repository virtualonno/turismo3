#ifndef CORE_RACE_SHOW_ROOM_CAR_H
#define CORE_RACE_SHOW_ROOM_CAR_H

#include "core/race/car_physics.h"

// The unit codes callers pass as a mode. The peaks come back in the unit the player chose.
enum ShowRoomUnit {
    ShowRoomPs = ('p' << 8) | 's',
    ShowRoomDkgm = ('d' << 24) | ('k' << 16) | ('g' << 8) | 'm'
};

class ShowRoomCar {
    CarEngineSpec spec;
    CarParamsSub params;
    EngineGraph graph;

public:
    void setup(CarEquipments *car, EngineCondition *condition);
    int setup(const char *name);
    float maxSteer();
    short trackMm(int axle) const { return spec.trackMm[axle]; }
    short massKg() const { return spec.massKg; }
    float frontTireRadius() const { return params.transmission.tireRadius[0]; }
    float lowerLimit(int wheel);
    float upperLimit(int wheel);
    float rideHeight(int wheel, float steer, float travel);
    float wheelX(int wheel, float steer, float travel);
    float wheelZ(int wheel, float steer, float travel);
    float wheelToe(int wheel, float steer, float travel);
    float wheelCamber(int wheel, float steer, float travel);
    unsigned int driveLayout();
    int peakPower(int *rpm, int mode, int rated);
    int peakTorque(int *rpm, int mode, int rated);
    int topSpeed(int mode, int rated);
    int caster(unsigned char *low, unsigned char *high);
    int toe(int wheel, signed char *low, signed char *high);
    int camber(int wheel, unsigned char *low, unsigned char *high);
    int wheelOffset(int wheel, signed char *low, signed char *high);
    int height(int wheel, unsigned char *low, unsigned char *high);
    void setCaster(int value);
    void setToe(int wheel, int value);
    void setCamber(int wheel, int value);
    void setWheelOffset(int wheel, int value);
    void setHeight(int wheel, int value);
    void refresh();
};

#endif
