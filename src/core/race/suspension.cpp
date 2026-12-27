#include "core/graphics/ee_math.h"
#include "core/graphics/scene_light.h"
#include "core/race/dynamics_conductor.h"
#include "core/race/orientation.h"
#include <new>
#include "core/system/unit_arena_64.h"

float sceneAtan2(float y, float x);

extern float bumpAmplitude[16];
extern float bumpFrequency[16];
extern signed char scaleBumps[16];
extern signed char bumpShape[16];

float roadBump(float x, float z, float frequency, int shape) {
    float wave = raceCosine(frequency * x) + raceSine(frequency * z);
    switch (shape) {
    case 0:
        break;
    case 1: {
        float square = wave * wave;
        if (wave < 0.0f) {
            square = -square;
        }
        wave = square;
        break;
    }
    }
    return wave;
}

void CarPhysics::sampleRoad() {
    CarStateSub *s = &state;
    RaceCourse *track = course;
    CourseContact *points = contacts;
    int flagged = 0;
    int offTrack = 0;
    int i;
    for (i = 0; i < 4; ++i) {
        WheelState *wheel = &s->wheels[i];
        CourseContact *hit = &contacts[i];
        float point[3];
        point[0] = s->position[0] + wheel->offset[0];
        point[1] = s->position[1] + wheel->offset[1];
        point[2] = s->position[2] + wheel->offset[2];
        hit->x = point[0];
        hit->y = point[2];
        hit->z = -point[1];
    }
    track->sampleWheels(points);
    for (i = 0; i < 4; ++i) {
        CourseContact *hit = &contacts[i];
        WheelState *wheel = &s->wheels[i];
        if (hit->missed) {
            wheel->roadBump = 0.0f;
            continue;
        }
        wheel->roadHeight = wheel->previousHeight = hit->height;
        wheel->surface = hit->surfaceType();
        wheel->material = hit->reserved;
        wheel->surfaceFlags = hit->secondary;
        if (hit->secondary & 1) {
            ++flagged;
        }
        if (hit->offTrack()) {
            ++offTrack;
        }
        int type = wheel->surface;
        float amplitude = bumpAmplitude[type];
        if (amplitude == 0.0f) {
            wheel->roadBump = 0.0f;
        } else {
            int shape = bumpShape[type];
            float wave = roadBump(hit->x, hit->z, bumpFrequency[type], shape);
            if (scaleBumps[wheel->surface]) {
                wave *= wheel->bumpScale;
            }
            wheel->roadBump = wave * amplitude;
        }
    }
    s->courseHint = points->hint;
    s->pitFlags &= ~0x10;
    if (flagged && conductor->v39()) {
        s->pitFlags |= 0x10;
    }
    conductor->wheelContacts(this, flagged, offTrack);
}

float SuspensionParams::damping(float speed) {
    if (speed < 0.0f) {
        if (speed < -1.0f) {
            speed = -1.0f;
        }
        return compression[1] + compression[2] * EeMath::sqrt(-speed - compression[0]);
    }
    if (speed > 1.0f) {
        speed = 1.0f;
    }
    return -rebound[1] - rebound[2] * EeMath::sqrt(speed - rebound[0]);
}

float CarStateSub::applySpring(WheelState *wheel, SuspensionParams *axle, int index, float travel) {
    if (travel > axle->upperLimit) {
        wheel->travel = axle->upperLimit;
        wheel->load = 0.0f;
        wheel->travelSpeed = 0.0f;
        wheel->springForce = -axle->preload;
        wheel->dampingForce = 0.0f;
        return -axle->preload;
    }
    float height = travel < axle->lowerLimit ? axle->lowerLimit : travel;
    float compression = height - axle->bumpStop;
    float spring = -height * axle->springRate;
    if (compression < 0.0f) {
        spring += compression * compression * axle->bumpRate;
    }
    float speed = inverseStep * (travel - wheel->travel);
    wheel->travelSpeed = speed;
    float damping = axle->damping(speed);
    if (speed < 0.0f && compression < 0.0f) {
        if (speed < -1.0f) {
            speed = -1.0f;
        }
        damping -= axle->bumpDamping * speed;
    }
    wheel->dampingForce = damping;
    wheel->travel = height;
    wheel->springForce = spring;
    float force = spring + damping;
    wheel->load = force + axle->preload;
    if (wheel->load < 0.0f) {
        wheel->load = 0.0f;
    }
    return force;
}

float antiRollForce(WheelState *left, WheelState *right, SuspensionParams *axle) {
    float delta = left->travel - right->travel;
    if (delta >= 0.0f) {
        return axle->antiRoll * delta * delta;
    }
    return -axle->antiRoll * delta * delta;
}

void CarStateSub::measureTravel(CarParamsSub *params, float scale) {
    float z = position[2];
    float offsets[4];
    offsets[0] = offsets[1] = -params->transmission.tireRadius[0] + params->suspension[0].restHeight;
    offsets[2] = offsets[3] = -params->transmission.tireRadius[1] + params->suspension[1].restHeight;
    for (int i = 0; i < 4; ++i) {
        WheelState *wheel = &wheels[i];
        suspensionTravel[i] = (z + wheel->offset[2] - wheel->roadHeight - wheel->roadBump) * scale + offsets[i];
    }
}

int CarStateSub::travelMask(CarParamsSub *params, int mask) {
    int bit = 1;
    for (int i = 0; i < 4; ++i) {
        if (suspensionTravel[i] < params->suspension[i >> 1].lowerLimit) {
            mask |= bit;
        }
        bit <<= 1;
    }
    return mask;
}

float pitJackHeight(int timer, int *phase) {
    const int duration = raceFramesPerSecond * 5;
    const int ramp = raceFramesPerSecond / 2;
    if (timer >= duration - ramp) {
        *phase = 1;
        return (duration - timer) * 0.29999998f / ramp;
    }
    if (timer >= ramp) {
        *phase = 2;
        return 0.29999998f;
    }
    *phase = 0;
    return 0.0f;
}

int CarStateSub::lift(float distance) {
    float z = groundPosition[2] + distance;
    if (z < position[2]) {
        return 0;
    }
    position[2] = z;
    velocity[2] = rollRate = pitchRate = angles[pitchAxis] = angles[rollAxis] = 0.0f;
    return 1;
}

void CarPhysics::updateTravel() {
    CarStateSub *s = &state;
    CarParamsSub *p = &params;
    s->travelScale = s->groundAxes[2][2] / s->axes[2][2];
    s->measureTravel(p, s->travelScale);
    s->bottomedWheelMask = s->travelMask(p, 0);
}

float CarParamsSub::wheelCamber(int wheel, float steer, float travel) {
    int axle = wheel >> 1;
    float angle = camber[axle] + camberGain[axle] * travel;
    if (wheel < 2 && casterFactor != 0.0f) {
        float change = steer * casterFactor;
        if (change >= 0.0f) {
            if (wheel == 0) {
                angle += steerRatio[0] * change;
            } else {
                angle -= steerRatio[1] * change;
            }
        } else {
            if (wheel == 0) {
                angle += steerRatio[1] * change;
            } else {
                angle -= steerRatio[0] * change;
            }
        }
    }
    return angle;
}

float CarParamsSub::wheelX(int wheel, float steer, float travel) {
    int axle = wheel >> 1;
    float arm = armLength[axle];
    float x = axle == 0 ? halfTrack[0] : halfTrack[1];
    if (arm != 0.0f) {
        x -= (1.0f - raceSine(sceneAtan2(travel, arm))) * arm;
    }
    x = (wheel & 1) ? x : -x;
    return x;
}

void CarPhysics::updateSuspension() {
    CarStateSub *s = &state;
    CarParamsSub *p = &params;
    WheelState *rearLeft = &s->wheels[2];
    WheelState *rearRight = &s->wheels[3];
    WheelState *wheel = s->wheels;
    for (int i = 0; i < 4; ++i, ++wheel) {
        SuspensionParams *axle = &p->suspension[i >> 1];
        s->applySpring(wheel, axle, i, s->suspensionTravel[i]);
        float travel = wheel->travel - axle->referenceHeight;
        wheel->lateralOffset = p->wheelX(i, s->steerAngle, travel);
        wheel->camber = p->wheelCamber(i, s->steerAngle, travel);
    }
    float front = antiRollForce(&s->wheels[0], &s->wheels[1], &p->suspension[0]);
    float rear = antiRollForce(rearLeft, rearRight, &p->suspension[1]);
    float pitch = p->longitudinalTransfer * (-s->roadDragForce + s->longitudinalForce);
    float roll = p->lateralTransfer * -s->f_4c8;
    s->suspensionForce[0] = s->wheels[0].springForce - front - s->aeroDownforce[0] * 0.5f + pitch + roll;
    s->suspensionForce[1] = s->wheels[1].springForce + front - s->aeroDownforce[0] * 0.5f + pitch - roll;
    s->suspensionForce[2] = s->wheels[2].springForce - rear - s->aeroDownforce[1] * 0.5f - pitch + roll;
    s->suspensionForce[3] = s->wheels[3].springForce + rear - s->aeroDownforce[1] * 0.5f - pitch - roll;
}

int updatePitJack(CarPhysics *car) {
    CarStateSub *state = &car->state;
    float dt = car->distanceScale;
    if (state->pitTimer == 0) {
        return 0;
    }
    int mode;
    float height = pitJackHeight(state->pitTimer, &mode);
    if (state->lift(height)) {
        if (mode == 2) {
            float target = car->conductor->pitBoxValue(state->pitBoxId);
            float diff = angleDifference(target, state->angles[headingAxis]);
            if (diff != 0.0f) {
                float step = dt * 0.5235988f;
                if (diff > step) {
                    state->angles[headingAxis] += step;
                } else if (diff < -step) {
                    state->angles[headingAxis] -= step;
                } else {
                    state->angles[headingAxis] = target;
                }
            }
        }
        carAxes(state->axes[0], state->axes[1], state->axes[2], state->angles[pitchAxis], state->angles[rollAxis], state->angles[headingAxis]);
        return 1;
    }
    return 0;
}

void CarPhysics::wheelForces(float *total, float *moment) {
    CarParamsSub *p = &params;
    CarStateSub *s = &state;
    float force = 0.0f;
    float torque = 0.0f;
    for (int i = 0; i < 4; ++i) {
        WheelState *wheel = &s->wheels[i];
        float value = s->orientation[i].cosSteer * (wheel->driveForce + wheel->sideForce) * p->transmission.tireWidth[i >> 1];
        force += value * p->axleScale[i >> 1];
        if (i < 2) {
            torque += value / p->axleDistance[0];
        } else {
            torque -= value / p->axleDistance[1];
        }
    }
    *total = force;
    *moment = torque;
}

void integrateWheelForces(CarPhysics *car) {
    CarStateSub *state = &car->state;
    CarParamsSub *params = &car->params;
    float dt = car->distanceScale;
    float force, moment;
    car->wheelForces(&force, &moment);
    if (updatePitJack(car)) return;

    float rate = state->rollRate +
        ((state->suspensionForce[0] + state->suspensionForce[1] +
          state->wheels[0].dampingForce + state->wheels[1].dampingForce) * params->pitchInertia[0] -
         (state->suspensionForce[2] + state->suspensionForce[3] +
          state->wheels[2].dampingForce + state->wheels[3].dampingForce) * params->pitchInertia[1] + force) * dt;
    if (rate > 1.5707964f) rate = 1.5707964f;
    else if (rate < -1.5707964f) rate = -1.5707964f;
    state->angles[pitchAxis] += rate * dt;
    if (state->angles[pitchAxis] < -0.7853982f) {
        state->angles[pitchAxis] = -0.7853982f;
        rate = 0.0f;
    } else if (state->angles[pitchAxis] > 0.7853982f) {
        state->angles[pitchAxis] = 0.7853982f;
        rate = 0.0f;
    }
    state->rollRate = rate;

    rate = state->pitchRate +
        ((state->suspensionForce[0] - state->suspensionForce[1] +
          state->wheels[0].dampingForce - state->wheels[1].dampingForce) * params->rollInertia[0] +
         (state->suspensionForce[2] - state->suspensionForce[3] +
          state->wheels[2].dampingForce - state->wheels[3].dampingForce) * params->rollInertia[1]) * dt;
    if (rate > 1.5707964f) rate = 1.5707964f;
    else if (rate < -1.5707964f) rate = -1.5707964f;
    state->angles[rollAxis] += rate * dt;
    if (state->angles[rollAxis] < -0.7853982f) {
        state->angles[rollAxis] = -0.7853982f;
        rate = 0.0f;
    } else if (state->angles[rollAxis] > 0.7853982f) {
        state->angles[rollAxis] = 0.7853982f;
        rate = 0.0f;
    }
    state->pitchRate = rate;

    carAxes(state->axes[0], state->axes[1], state->axes[2], state->angles[pitchAxis], state->angles[rollAxis], state->angles[headingAxis]);
    float accel = state->suspensionForce[0] + state->suspensionForce[1] +
                   state->suspensionForce[2] + state->suspensionForce[3] +
                   state->wheels[0].dampingForce + state->wheels[1].dampingForce +
                   state->wheels[2].dampingForce + state->wheels[3].dampingForce;
    accel += moment;
    accel *= params->invSprungMass;
    state->f_4cc = accel - state->axes[2][2] * 9.8f;
    accel *= dt;
    for (int i = 0; i < 3; ++i) state->velocity[i] += state->axes[2][i] * accel;
    state->velocity[2] -= dt * 9.8f;
}

extern "C" void updateWheelOffsets(CarPhysics *car);

void measureSuspensionTravel(CarPhysics *car) {
    CarStateSub *state = &car->state;
    CarParamsSub *params = &car->params;
    if (!state->bottomedWheelMask) return;
    updateWheelOffsets(car);
    state->measureTravel(params, state->travelScale);
    state->bottomedWheelMask = state->travelMask(params, state->bottomedWheelMask << 4);
    if (state->bottomedWheelMask & 15) {
        float depth[4];
        float lift = 0.0f;
        float weight = params->rearWeight;
        for (int i = 0; i < 4; ++i) {
            depth[i] = params->suspension[i >> 1].lowerLimit - state->suspensionTravel[i];
            if (depth[i] < 0.0f) depth[i] = 0.0f;
        }
        float front = (depth[0] + depth[1]) * 0.5f;
        float rear = (depth[2] + depth[3]) * 0.5f;
        float left = depth[0] + (depth[2] - depth[0]) * weight;
        float right = depth[1] + (depth[3] - depth[1]) * weight;
        if (left != 0.0f || right != 0.0f) {
            if (left > right) {
                state->angles[rollAxis] += sceneAtan2(left - right, params->trackWidth);
                lift = right * 0.5f;
            } else if (left < right) {
                state->angles[rollAxis] += sceneAtan2(left - right, params->trackWidth);
                lift = left * 0.5f;
            } else {
                lift = left * 0.5f;
            }
        }
        if (front != 0.0f || rear != 0.0f) {
            float height;
            if (front > rear) {
                state->angles[pitchAxis] += sceneAtan2(front - rear, params->wheelbase);
                height = rear * 0.5f;
            } else if (front < rear) {
                state->angles[pitchAxis] += sceneAtan2(front - rear, params->wheelbase);
                height = front * 0.5f;
            } else {
                height = front * 0.5f;
            }
            lift += height;
        }
        state->position[2] += lift;
    }
    carAxes(state->axes[0], state->axes[1], state->axes[2], state->angles[pitchAxis], state->angles[rollAxis], state->angles[headingAxis]);
    float along = 0.0f, across = 0.0f;
    for (int i = 0; i < 3; ++i) {
        float speed = state->velocity[i];
        along += state->groundAxes[0][i] * speed;
        across += state->groundAxes[1][i] * speed;
    }
    float climb = along * state->groundAxes[0][2] + across * state->groundAxes[1][2];
    if (climb > 0.0f) climb = 0.0f;
    if (state->velocity[2] < climb) state->velocity[2] = climb;
}
