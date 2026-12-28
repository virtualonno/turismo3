#ifndef CORE_RACE_MAP_CAR_H
#define CORE_RACE_MAP_CAR_H

#include "core/race/car_physics.h"

class RaceCourse;

struct MapClock {
    unsigned char pad[0xb7b0];
    float fraction;
};

// View of the simulation state and the render samples following the contacts.
struct MapCar {
    unsigned int raceSession;
    MapClock *clock;
    RaceCourse *course;
    unsigned int drivingRecord;
    CarParamsSub params;
    float distanceScale;
    float timeOffset;
    CarControl control;
    CarStateSub state;
    CourseContact contacts[4];
    float position[3];
    float angles[3];
    float sample;
    float nextPosition[3];
    float nextAngles[3];
    float nextRotation[3];
    float nextGroundPitch, nextGroundRoll;
    float nextTravel[4];
    float nextSteer[4], nextCamber[4], nextOffset[4];
    float wheelRotation[4];
    float reserved[4];
    float nextScaleX[4], nextScaleY[4];
    float nextContact[4][3];
    float nextWear[4];
    float nextSample;
    float nextHeadingOffset, nextPitchOffset;
    float nextProgress;

    float positionX(float t) const;
    float progress(float t) const;
    float positionY(float t) const;
    float positionZ(float t) const;
    float pitch(float t) const;
    float roll(float t) const;
    float heading(float t) const;
    float headingAngle(float t) const;
    float angleX(float t) const;
    float angleY(float t) const;
    float angleZ(float t) const;
    float groundPitch(float t) const;
    float groundRoll(float t) const;
    float wheelHeight(int i, float t) const;
    float wheelWearScale(int i, float t) const;
    float wheelOffset(int i, float t) const;
    float wheelSteer(int i, float t) const;
    float wheelCamber(int i, float t) const;
    float contactScaleX(int i, float t) const;
    float contactScaleY(int i, float t) const;
    float sampleValue(float t) const;
    float currentX() const;
    float currentY() const;
    float currentZ() const;
};

#endif
