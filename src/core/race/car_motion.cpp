#include "core/race/car_physics.h"
#include "core/race/orientation.h"
#include "core/race/race_units.h"
#include "core/graphics/scene_light.h"

float sceneAtan2(float y, float x);

void CarPhysics::groundOrientation() {
    CarStateSub *s = &state;
    CarParamsSub *p = &params;
    float height[4];
    for (int i = 0; i < 4; ++i) {
        height[i] = s->wheels[i].previousHeight;
    }
    float left = height[0] + (height[2] - height[0]) * p->rearWeight;
    float right = height[1] + (height[3] - height[1]) * p->rearWeight;
    s->groundPosition[0] = s->position[0];
    s->groundPosition[1] = s->position[1];
    s->groundPosition[2] = (left + right) * 0.5f;
    s->groundAngles[pitchAxis] = sceneAtan2((height[0] + height[1] - (height[2] + height[3])) * 0.5f, p->wheelbase);
    s->groundAngles[rollAxis] = sceneAtan2(left - right, p->trackWidth);
    carAxes(s->groundAxes[0], s->groundAxes[1], s->groundAxes[2], s->groundAngles[pitchAxis], s->groundAngles[rollAxis], s->angles[headingAxis]);
}

void CarPhysics::wheelVelocities() {
    CarParamsSub *p = &params;
    CarStateSub *s = &state;
    float lateral[4], longitudinal[4];
    lateral[0] = lateral[1] = -p->axleDistance[0] * s->yawRate;
    lateral[2] = lateral[3] = p->axleDistance[1] * s->yawRate;
    longitudinal[0] = -p->halfTrack[0] * s->yawRate;
    longitudinal[1] = -longitudinal[0];
    longitudinal[2] = -p->halfTrack[1] * s->yawRate;
    longitudinal[3] = -longitudinal[2];
    for (int i = 0; i < 4; ++i) {
        WheelState *wheel = &s->wheels[i];
        wheel->longitudinalSpeed = s->vx + longitudinal[i];
        wheel->lateralSpeed = s->vy + lateral[i];
    }
}

void CarPhysics::projectVelocity() {
    CarStateSub *s = &state;
    float x = 0.0f;
    float y = 0.0f;
    for (int i = 0; i < 3; ++i) {
        float v = s->velocity[i];
        x += s->groundAxes[0][i] * v;
        y += s->groundAxes[1][i] * v;
    }
    s->vx = x;
    s->vy = y;
    wheelVelocities();
}

void CarPhysics::updateWheelSpeed() {
    CarStateSub *s = &state;
    CarParamsSub *p = &params;
    int moving[2];
    moving[0] = moving[1] = 0;
    int i;
    for (i = 0; i < 4; ++i) {
        WheelState *wheel = &s->wheels[i];
        if (!wheel->locked) {
            float angle = wheel->steer;
            float forward = raceSine(angle) * wheel->longitudinalSpeed;
            wheel->rollingSpeed = forward - raceCosine(angle) * wheel->lateralSpeed;
            moving[i >> 1] = 1;
        }
    }
    for (i = 0; i < 2; ++i) {
        if (moving[i] || p->transmission.diffType[i] == 0) {
            float speed = (s->wheels[2 * i].rollingSpeed + s->wheels[2 * i + 1].rollingSpeed) * 0.5f;
            s->axleSpeed[i] = p->transmission.inverseRadius[i] * speed;
        }
    }
}

void CarPhysics::smoothSpeed() {
    float step = distanceScale * 111.111115f;
    if (speed > meterSpeed) {
        meterSpeed += step;
        if (meterSpeed > speed) {
            meterSpeed = speed;
        }
    } else {
        meterSpeed -= step;
        if (speed > meterSpeed) {
            meterSpeed = speed;
        }
    }
}

void CarPhysics::setCondition(const EngineCondition *condition) {
    state.condition = *condition;
    state.odometerRemainder = 0.0f;
}

void CarPhysics::advanceDistance() {
    CarStateSub *s = &state;
    float step = speed;
    if (step < 0.0f) {
        return;
    }
    step *= distanceScale;
    s->odometerRemainder = s->condition.advanceOdometer(s->odometerRemainder + step);
    s->distance += step;
    if (s->distance >= 8000000.0f) {
        s->distance -= 8000000.0f;
    }
}

#if GT3_CONVERTED_UNITS
float CarPhysics::displayDistance() {
    float value = state.distance;
    if (raceUnits.distanceUnit == 1) {
        value *= 0.625f;
    }
    return value;
}
#endif

void CarPhysics::updateSpeed() {
    CarStateSub *s = &state;
    projectVelocity();
    speed = s->vx;
    advanceDistance();
    if (speed < 0.0f) {
        speed = -speed;
    }
    float step = engineCorrection.stepDistance(this);
    s->condition.advanceEngine(step);
    s->condition.advanceOil(step);
    if (!s->isFinished && maxSpeed < speed) {
        maxSpeed = speed;
    }
    smoothSpeed();
    updateWheelSpeed();
}
