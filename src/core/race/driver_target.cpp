#include "core/race/dynamics_conductor.h"
#include "core/race/r5900_math.h"
#include "core/race/solitaire_layout.h"
#include "core/ai/course_line.h"
#include "core/race/car_physics.h"
#include "core/system/video_mode.h"
#include "core/race/driver_line.h"
#include "core/race/car_status.h"
#include "core/race/driver_controls.h"
#include <new>
#include "core/system/unit_arena_64.h"

unsigned enterCarPitLaneState(unsigned);
int driverLineRunPointCount(unsigned, unsigned);
RunPoint *driverLineRunPoints(unsigned, unsigned);
int evalRunLinePos(CourseLineAccessor *self, int lineIdx, int hintIdx, float dist, float *outX, float *outZ, float *outY);
int sampleCourseLinePos(CourseLineAccessor *accessor, int lineIdx, int hintIdx, float dist,
                        float *outX, float *outZ, float *outY);
float sceneAtan2(float y, float x);
float raceSine(float angle);
float raceCosine(float);
float angleDifference(float target, float current);
void advanceDriverLine(DriverLine *line);
void choosePassingLine(DriverLine *line);
int pitSlotIsBlocked(PitSlot *slot) __asm__("pitSlotIsBlocked__Fv");
int pitSlotFrontHitIndex(unsigned slot);
int pitSlotRearHitIndex(unsigned slot);
int conductorIsLinkedCourse(unsigned race);
float brakingMargin(DriverLine *) __asm__("driverLineBrakingMargin__Fv");
int wrapLinePoint(int point, int count) __asm__("driverLineWrapPointIndex__FUlUl");

unsigned long driverLineWrapPointIndex(unsigned long param_0, unsigned long param_1) {
    unsigned long val_1;

    val_1 = param_0;
    return val_1 != param_1 ? val_1 : 0;
}

static inline int updateLinePoint(DriverLine *line, CarStateSub *state, RunPoint *points, int count, float length) {
    int changed = 0;
    if (line->point == 0 && state->progress > length * 0.5f) {
        line->point = count;
        changed = 1;
    } else if (line->point < count && points[line->point].dist <= state->progress) {
        ++line->point;
        changed = 1;
    } else if (line->point == count && state->progress < length * 0.5f) {
        line->point = 0;
        changed = 1;
    } else if (line->point != 0 && state->progress < points[line->point - 1].dist) {
        --line->point;
        changed = 1;
    }
    return changed;
}

/* Braking grip of the front tires with half the car's weight on them, scaled by each wheel's own factor unless pit flag 0x10 is set. */
static inline float brakingGrip(CarParamsSub *params, CarStateSub *state, int surface) {
    float grip = params->tireSurface(0, surface)->surfaceGrip[surface];
    TireSurfaceParams *tire = params->tireSurface(0, surface);
    grip *= tire->lastCurve.evaluate(params->dragBase * 0.5f / params->transmission.tireWidth[0]);
    grip *= tire->resistanceY[14];
    grip *= params->camberCurve[0];
    if (state->pitFlags & 0x10) return grip;
    return grip * (state->wheels[0].wearGripFactor + state->wheels[1].wearGripFactor) * 0.5f;
}

extern "C" void resetDriverTarget(DriverState *state);

/* Follows the course line and returns a scale for the throttle, easing off as the braking point nears. */
extern "C" float evaluateDriverLine(DriverLine *line) {
    CarPhysics *car = line->car;
    CourseLineAccessor *lane = (CourseLineAccessor *)line->lane;
    CarStateSub *state = &car->state;
    CarParamsSub *params = &car->params;
    float throttleScale = 1.0f;
    line->maneuver = 0;
    if (line->index == 4) return throttleScale;
    int count = driverLineRunPointCount((unsigned)line, line->index);
    RunPoint *points = driverLineRunPoints((unsigned)line, line->index);
    if (updateLinePoint(line, state, points, count, lane->course->length())) advanceDriverLine(line);
    LineTuning *tuning = &line->tuning;
    if (line->previousType != 3 && line->previousType != 4) {
        if (line->type != 0 && state->vx > line->speed) {
            float shed = (state->vx + line->speed) * (state->vx - line->speed);
            float grip = brakingGrip(params, state, points[wrapLinePoint(line->point, count)].surface);
            float limit = 1.0f / (grip * 2.0f * 9.8f);
            float perSpeed = params->aeroScale;
            if (perSpeed < limit) perSpeed = limit;
            perSpeed *= 1.0f - raceCosine(points[wrapLinePoint(line->point, count)].dirX);
            float distance = shed * perSpeed;
            float bias = (float)(signed char)points[wrapLinePoint(line->point, count)].adjustments[0] * 0.01 + 1.0;
            if (bias < 0.1f) bias = 0.1f;
            distance *= bias;
            if (tuning->initial < 1.0f) distance *= tuning->initial;
            if (line->laneTimer == 0 && line->caution > 0.0f) distance += line->caution * 20.0f;
            RunPoint *point = &points[wrapLinePoint(line->point, count)];
            float dx = point->x - state->position[0];
            float dz = point->z - state->position[1];
            float remaining = eeSqrtf(dx * dx + dz * dz);
            if (distance < remaining) {
                float slack = 0.0f;
                if (tuning->initial > 1.0f) slack = distance * (tuning->initial - 1.0f);
                float gap = remaining - distance;
                if (gap < slack + brakingMargin(line)) line->maneuver = 1;
                if (slack > 0.0f && gap < slack) throttleScale = gap / slack;
            } else {
                if (line->previousType == 0) line->previousType = 3;
                else line->previousType = 4;
                line->maneuver = 2;
            }
        }
    } else {
        line->maneuver = 2;
    }
    if (line->index != 3) throttleScale *= tuning->weight;
    return throttleScale;
}

float speedFeedback(float target, float speed, float input, float gain) {
    float error = target - speed;
    if (error < -2.777778f)
        error = -2.777778f;
    else if (error > 2.777778f)
        error = 2.777778f;
    float result = input + gain * error;
    if (result > 1.0f)
        return 1.0f;
    if (result < 0.0f)
        result = 0.0f;
    return result;
}

void regulateDriverSpeed(DriverControls *driver, float speed, float gain) {
    CarStateSub *state = &driver->car->state;
    driver->throttle = speedFeedback(state->vx, speed - 0.5555556f, 0.75f, gain);
    if (driver->throttle == 0.0f && speed < state->vx) driver->brake = 1.0f;
    if (driver->throttle != 1.0f && driver->throttle != 0.0f) {
        driver->hold = VideoFrameRate / 5;
    }
}

float lookAheadOffset(CourseLineAccessor *accessor, CarStateSub *state, int lineIndex,
                      int hintIndex, float distance, float *outX, float *outZ) {
    float x, z, y;
    float dx, dz;
    for (int i = 0; i < 10; ++i) {
        float dist = state->progress + distance;
        if (lineIndex != 4) {
            evalRunLinePos(accessor, lineIndex, hintIndex, dist, &x, &z, &y);
        } else {
            sampleCourseLinePos(accessor, 4, hintIndex, dist, &x, &z, &y);
        }
        dx = x - state->position[0];
        dz = z - state->position[1];
        if (eeSqrtf(dx * dx + dz * dz) >= 5.0f) {
            break;
        }
        if (i < 9) {
            distance += 1.0f;
        }
    }
    *outX = dx;
    *outZ = dz;
    return distance;
}

void DriverLine::approach(float target) {
    float step = tuning.steerStepRate * car->distanceScale;
    if (value < target) {
        value += step;
        if (value > target)
            value = target;
    } else if (value > target) {
        value -= step;
        if (value < target)
            value = target;
    }
}

void stopDriver(DriverState *driver, float target) {
    CarStateSub *state = &driver->car->state;
    resetDriverTarget(driver);
    ((DriverLine *)driver)->approach(target);
    driver->target = 0.0f;
    float x = state->velocity[0], y = state->velocity[1], z = state->velocity[2];
    float yaw = state->yawRate, pitch = state->pitchRate, roll = state->rollRate;
    float speed = eeSqrtf(x * x + y * y + z * z);
    float rotation = eeSqrtf(yaw * yaw + pitch * pitch + roll * roll);
    int stopped = 0;
    if (speed < 0.25f * (1.0f / 3.6f) && rotation < 0.05235988f) stopped = 1;
    if (stopped) {
        driver->delta = 0.0f;
        enterCarPitLaneState((unsigned)driver->car);
    } else if (state->pitState != 5) {
        driver->delta = 1.0f;
    }
}

extern "C" {

void centerDriverTarget(DriverState *state) {
    resetDriverTarget(state);
    ((DriverLine *)state)->approach(0.0f);
    state->target = 0.0f;
    state->delta = 0.0f;
}

float interpolateDriverTarget(DriverState *state, float t) {
    if (t <= 0.0f) return state->start;
    float fraction = state->rate * t;
    if (fraction >= 1.0f) return state->end;
    return state->start + fraction * (state->end - state->start);
}

void resetDriverTarget(DriverState *state) {
    state->level = state->car->state.steerAngle;
    state->target = 0.0f;
    state->delta = 0.0f;
    state->counter = 0;
    state->timer = 0;
    if (state->remaining > 0.0f) {
        state->remaining -= state->car->distanceScale;
        if (state->remaining < 0.0f) state->remaining = 0.0f;
    }
}

}

extern "C" void updateDriverControls(DriverControls *driver) {
    CarPhysics *car = driver->car;
    CarStateSub *state = &car->state;
    float input = driver->throttle;
    if (driver->mode == 1 || driver->mode == 2) {
        float previous = state->f_428;
        float target = input;
        if (previous < target) {
            input = previous + car->distanceScale;
            if (target < input) input = target;
        } else {
            input = previous - car->distanceScale;
            if (input < target) input = target;
        }
    }
    state->appliedThrottle = input;
    state->f_428 = input;
    state->steerAngle = driver->steer;
    car->setLevel(driver->brake);
    state->shiftInput[0] = driver->command;
    if (driver->hold) state->shiftDelayFrames = driver->hold;
    state->f_523 = (int)(driver->steer * 100.0f / car->params.maxSteerRad);
}

/* The driving state held in CarPhysics::control, as the automatic driver uses it. */
struct AutomaticDriver {
    DynamicsConductor *conductor;
    CarPhysics *car;
    CourseLineAccessor *lane;
    DriverLineTuning tuning;
    float downforce;
    unsigned char steerMode;
    unsigned char index, point, previousType, type, pitGuided, previous;
    unsigned char pad87;
    unsigned short curveFrames;
    unsigned char pad8a[2];
    float previousSpeed, speed;
    float transition;
    unsigned char pad98[0xa0 - 0x98];
    float throttle, brake;
    short command, hold;
    unsigned char padac[3];
    signed char maneuver;
};

/* backOut reverses until the car faces its line; turnBack drives forward while steering round to it. */
enum SteerMode { followLine, backOut, turnBack };

#define KMH(speed) ((speed) * (1.0f / 3.6f))

/* Steers the car along its course line and picks the throttle and brake for the coming frame. */
void updateDriverTarget(DriverState *target) {
    AutomaticDriver *driver = (AutomaticDriver *)target;
    CarPhysics *car = driver->car;
    DynamicsConductor *race = driver->conductor;
    CourseLineAccessor *lane = driver->lane;
    CarStateSub *state = &car->state;
    CarParamsSub *params = &car->params;

    resetDriverTarget(target);
    if (state->pitState == 7) {
        stopDriver(target, 0.0f);
        return;
    }
    float throttleScale = evaluateDriverLine((DriverLine *)driver);
    DriverLineTuning *tuning = &driver->tuning;
    int direction = 0;
    int braking = 0;
    float excess = 0.0f;
    int blocked = pitSlotIsBlocked(race->pitManager.slotAt(state->carIndex));
    int hitFront = pitSlotFrontHitIndex((unsigned)race->pitManager.slotAt(state->carIndex));
    int hitRear = pitSlotRearHitIndex((unsigned)race->pitManager.slotAt(state->carIndex));
    float dirZ = -raceCosine(state->angles[headingAxis]);
    float dirX = raceSine(state->angles[headingAxis]);

    float lookAhead;
    if (state->pitState == 3) {
        lookAhead = 5.0f;
    } else if (state->pitState == 4 && driver->pitGuided) {
        lookAhead = 20.0f;
    } else if (driver->steerMode != followLine) {
        lookAhead = 40.0f;
        if (driver->steerMode == backOut) lookAhead = 10.0f;
    } else {
        lookAhead = interpolateDriverTarget((DriverState *)tuning, state->vx);
        int remaining = 2000 - (unsigned)race->elapsedTicks / 3;
        if (remaining > 0) lookAhead += remaining * 40.0f / 2000.0f;
    }

    float x, z;
    lookAhead = lookAheadOffset(lane, state, driver->index, driver->point, lookAhead, &x, &z);
    if (driver->transition > 0.0f) {
        float previousX, previousZ;
        lookAheadOffset(lane, state, driver->previous, driver->point, lookAhead, &previousX, &previousZ);
        x += (previousX - x) * driver->transition;
        z += (previousZ - z) * driver->transition;
    }
    float error = angleDifference(sceneAtan2(-x, z), state->angles[headingAxis]);
    float absError = error < 0.0f ? -error : error;

    float limit = 1.0471976f;
    if (driver->steerMode == backOut) {
        if (state->vx >= 0.0f) limit = 0.17453292f;
        else if (state->vx > KMH(-30.0f)) limit = 0.17453292f - state->vx * 0.87266463f / KMH(30.0f);
    }
    if (absError < limit || driver->steerMode == turnBack) {
        if (state->vx > KMH(-2.0f)) direction = 1;
        else braking = 1;
    } else {
        if (state->vx > KMH(2.0f)) braking = 1;
        else direction = -1;
    }

    switch (driver->steerMode) {
    case backOut:
        if (absError < limit) {
            if (state->vx > KMH(3.0f)) driver->steerMode = followLine;
            else driver->steerMode = turnBack;
        } else if (hitRear) {
            driver->steerMode = turnBack;
        }
        break;
    case turnBack:
        if (absError < 0.6981317f && state->vx > KMH(30.0f)) {
            driver->steerMode = followLine;
        } else if (hitFront) {
            if (blocked || absError > 1.0471976f) driver->steerMode = backOut;
        }
        break;
    default:
        if (absError > 1.3962634f) driver->steerMode = turnBack;
        else if (blocked) driver->steerMode = backOut;
        else if (hitRear && absError > 0.7853982f) driver->steerMode = turnBack;
        break;
    }

    int motion = 0;
    if (state->vx > KMH(2.0f)) motion = 1;
    else if (state->vx < KMH(-2.0f)) motion = -1;

    float steer;
    if (motion == 0) {
        steer = 0.0f;
    } else {
        if (direction == 1) {
            steer = 0.0f;
            int leftSurface = state->wheels[0].surface;
            int rightSurface = state->wheels[1].surface;
            TireSurfaceParams *left = params->tireSurface(0, leftSurface);
            TireSurfaceParams *right = params->tireSurface(1, rightSurface);
            float peak = (left->lateralY[8] + right->lateralY[8]) * 0.5f;
            if (driver->steerMode != followLine) {
                if (error > 1.3962634f) steer = peak;
                else if (error < -1.3962634f) steer = -peak;
            }
            if (steer == 0.0f) {
                float distance = x * x + z * z;
                float vx = state->velocity[0], vz = state->velocity[1];
                float speed = eeSqrtf(vx * vx + vz * vz);
                float moveX, moveZ;
                if (speed < KMH(5.0f)) {
                    moveZ = dirZ;
                    moveX = dirX;
                } else {
                    float heading = sceneAtan2(-vx, vz);
                    moveZ = -raceCosine(heading);
                    moveX = raceSine(heading);
                }
                float yawRate = speed * -2.0f * (moveX * x - moveZ * z) / distance;
                if (state->vx < 0.0f) yawRate = -yawRate;
                float current = state->yawRate;
                if (yawRate > 0.0f) {
                    if (yawRate > current) {
                        steer += (yawRate - current) * tuning->steerRate;
                        if (steer > peak) {
                            excess = steer / peak;
                            if (!conductorIsLinkedCourse((unsigned)race)) steer = peak;
                        }
                    }
                } else if (yawRate < 0.0f) {
                    if (yawRate < current) {
                        steer -= (current - yawRate) * tuning->steerRate;
                        if (steer < -peak) {
                            excess = -steer / peak;
                            if (!conductorIsLinkedCourse((unsigned)race)) steer = -peak;
                        }
                    }
                }
            }
            steer += (state->wheels[0].slipDirection + state->wheels[1].slipDirection) * 0.5f;
            if (steer > 0.7853982f) steer = 0.7853982f;
            else if (steer < -0.7853982f) steer = -0.7853982f;
        } else {
            if (error < -0.34906584f) steer = -0.5235988f;
            else if (error > 0.34906584f) steer = 0.5235988f;
            else steer = error * (0.5235988f / 0.34906584f);
        }
        if (motion == -1) steer = -steer;
    }

    if (state->pitState == 5 || state->pitState == 6) {
        stopDriver(target, steer);
        return;
    }
    if (state->driverKind == 1 || state->driverKind == 2 || state->pitState)
        ((DriverLine *)driver)->approach(steer);

    if (direction == 1) {
        int type;
        float curveSpeed, lineSpeed;
        driver->pitGuided = 0;
        if (driver->index == 4) {
            type = 3;
            lineSpeed = curveSpeed = KMH(20.0f);
            driver->pitGuided = 1;
        } else if (driver->index != 3) {
            curveSpeed = driver->previousSpeed;
            lineSpeed = driver->speed;
            type = driver->previousType;
            if (driver->steerMode == turnBack) curveSpeed = KMH(50.0f);
        } else {
            float length = lane->course->length();
            RunLine *line = lane->courseLines->lines[4];
            int count = line->count;
            RunPoint *points = line->points;
            float distance = state->progress;
            if (distance < length * 0.5f) distance += length;
            if (distance < points[1].dist) {
                curveSpeed = driver->previousSpeed;
                type = driver->previousType;
                lineSpeed = driver->speed;
            } else if (distance < points[2].dist) {
                curveSpeed = driver->previousSpeed;
                lineSpeed = tuning->pitLaneSpeed + KMH(2.0f);
                type = driver->previousType;
            } else if (distance < points[count - 3].dist) {
                type = 1;
                lineSpeed = curveSpeed = tuning->pitLaneSpeed + KMH(2.0f);
                driver->pitGuided = 1;
            } else {
                curveSpeed = driver->previousSpeed;
                lineSpeed = driver->speed;
                type = driver->previousType;
            }
        }
        if (driver->steerMode == turnBack) {
            regulateDriverSpeed((DriverControls *)driver, curveSpeed, -0.5f);
            driver->curveFrames = 0;
        } else {
            switch (type) {
            case 3:
                regulateDriverSpeed((DriverControls *)driver, lineSpeed, -2.0f);
                driver->curveFrames = 0;
                break;
            case 4:
                regulateDriverSpeed((DriverControls *)driver, lineSpeed, -1.0f);
                ++driver->curveFrames;
                break;
            case 1:
            case 2:
                if (!(state->pitFlags & 0x10) && driver->curveFrames >= tuning->sustainedCurveFrames)
                    curveSpeed += tuning->sustainedCurveBoost;
                regulateDriverSpeed((DriverControls *)driver, curveSpeed, -0.5f);
                if (driver->maneuver == 0) {
                    if (driver->throttle == 1.0f) {
                        if (type == 1) driver->maneuver = 4;
                        else driver->maneuver = 3;
                    } else {
                        driver->maneuver = 5;
                    }
                }
                ++driver->curveFrames;
                break;
            case 0:
                driver->curveFrames = 0;
                driver->throttle = 1.0f;
                break;
            }
            if (driver->curveFrames > 100 * VideoFrameRate) driver->curveFrames = 100 * VideoFrameRate;
        }
        driver->throttle *= throttleScale;
        if ((signed char)state->racePosition * 100 + 5000 < (int)((unsigned)race->elapsedTicks / 3))
            choosePassingLine((DriverLine *)driver);
    } else {
        if (direction == -1) {
            driver->throttle = 1.0f;
            driver->command = 1;
        } else {
            driver->throttle = 0.0f;
        }
        if (!braking) driver->brake = 0.0f;
        else driver->brake = 1.0f;
        driver->curveFrames = 0;
    }

    if (excess > 0.0f && state->f_436 >= 2) {
        float over = excess - 1.0f;
        float scale = 1.0f - tuning->excessThrottleScale * over;
        if (scale < 0.0f) scale = 0.0f;
        driver->throttle *= scale;
        over *= tuning->excessBrakeScale;
        driver->brake += over;
        if (driver->brake > 1.0f) driver->brake = 1.0f;
    }
}
