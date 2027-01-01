#include "core/camera/onboard_camera.h"
#include "core/camera/onboard_view.h"
#include "core/camera/return_spring.h"
#include "core/camera/rotation_damper.h"
#include "core/camera/shot_bank.h"
#include "core/camera/shot_car.h"
#include "core/camera/shot_race_events.h"
#include "core/camera/shot_selection.h"
#include "core/camera/shot_state.h"
#include "core/camera/shot_transition.h"
#include "core/camera/designer_camera_state.h"
#include "core/camera/zoom_projection.h"
#include "core/camera/zoom_projection_types.h"
#include "core/graphics/ee_math.h"
#include "core/graphics/pgl_matrix.h"
#include "core/menu/interrupt_lock.h"
#include "core/race/car_physics.h"
#include "core/race/loop_intervals.h"
#include "core/race/race_course.h"
#include "core/system/video_mode.h"
#include "core/system/virtual_slot.h"
#include <math.h>
#include <new>
#include "core/system/unit_arena_64.h"
#include "core/system/rtti_runtime.h"

#ifndef EE_UINT128_TYPEDEF
#define EE_UINT128_TYPEDEF
typedef unsigned int uint128_t __attribute__((mode(TI)));
#endif

struct ReplayCameraInit;
struct ReplayCameraArg;
struct DrivingInput;

void initReplayCamera(ReplayCameraInit *cam, ReplayCameraArg *arg);
float shotSpringGain(unsigned int spring);

extern const VirtualSlot dualCameraDispatch[];

extern "C" {
void releaseOnBoardCamera(void *camera, int flags);
void destroyRotationDamper(void *, int);
float resetRotationDamper(RotationDamperState *damper, float angle, float target, float gain, int mode, float scale);
float stepRotationDamper(RotationDamperState *damper, float angle, float limit, float gain, int snap);
void *callOnBoardCameraTypeInfo(void) __asm__("__tf13OnBoardCamera");
extern int __ti13OnBoardCamera[3];
}

struct ShotTimeRange {
    unsigned char reserved[4];
    float startTime;
    float endTime;
};

struct ShotClampState {
    unsigned int clamped;
};

float normalizeShotTimeRange(unsigned int rangePtr, unsigned int clampStatePtr, float distance) {
    struct ShotTimeRange *range;
    float start, ratio;
    struct ShotClampState *clampState;

    range = (struct ShotTimeRange *)rangePtr;
    start = range->startTime;
    ratio = (distance - start) / (range->endTime - start);
    clampState = (struct ShotClampState *)clampStatePtr;
    clampState->clamped = 0;
    if (ratio < 0.0f) {
        clampState->clamped = 1;
        ratio = 0.0f;
    }
    if (1.0f < ratio) {
        clampState->clamped = 1;
        ratio = 1.0f;
    }
    return ratio;
}

struct DesignerCameraBase {
    const VirtualSlot *dispatch;
    unsigned char enabled, tracking;
    char state[378];
    DesignerCameraBase() __asm__("initOnBoardCamera__FP18OnBoardCameraState");
    ~DesignerCameraBase() { releaseOnBoardCamera(this, 0); }
};

struct DesignerHeader {
    char reserved[8];
    DesignerHeader(DesignerCameraBase *base) {
        base->dispatch = reinterpret_cast<const VirtualSlot *>(dualCameraDispatch);
    }
};

struct DesignerRotation {
    char state[1104];
    DesignerRotation() __asm__("initRotationDamper__FP19RotationDamperState");
    ~DesignerRotation() { destroyRotationDamper(this, 0); }
};

struct DesignerCameraStorage : DesignerCameraBase {
    DesignerHeader header;
    DesignerRotation first, second;
    char reserved[16];
    unsigned seed;
    char shotData[5312 - 2620];
    DesignerCameraStorage() __asm__("__14DesignerCamera");
};

DesignerCameraStorage::DesignerCameraStorage() : header(this) {
    enabled = 1;
    seed = 0x87654321;
    tracking = 1;
}

void releaseDualCamera(const int **camera, int flags) {
    *camera = reinterpret_cast<const int *>(dualCameraDispatch);
    destroyRotationDamper((char *)camera + 1496, 2);
    destroyRotationDamper((char *)camera + 392, 2);
    releaseOnBoardCamera(camera, flags);
}

struct DesignerShot {
    unsigned flags;
    int timingHeader[5];
    int index;
    int lensAndCurveHeader[9];
    CameraCurve *eye[3];
};

struct DesignerView {
    char prefix[128];
    float aspect, previousAspect, zoom;
    char viewVectors[80];
    int frame, previous, rollStorage, mode, timer, holdFrames;
    RaceCourse *course;
    char onboardHeader[18];
    unsigned char mirrored;
    char onboardState[384 - 267];
    DesignerShot *shot;
    char yawDamperPrefix[1440 - 388];
    float yaw;
    char pitchDamperPrefix[2544 - 1444];
    float pitch;
    char springPrefix[2644 - 2548];
    short index, unused, start, end;
    float scale, speed, offset;
    ReturnSpring spring;
    int target, lap, shotMode;
    int shotFlags;
    short step, duration;
    float ratio;
    unsigned char forced, reversed, locked;
    DesignerSample samples[128];
};

void setupDesignerView(DesignerView *view, ShotState *state, int target, RaceCourse *course,
                       DesignerShot *shot, int index) {
    initReplayCamera((ReplayCameraInit *)view, (ReplayCameraArg *)state);
    view->target = target;
    view->frame = 0;
    view->previous = 0;
    view->ratio = 0.0f;
    view->zoom = 1.428148f;
    view->lap = state->lap;
    view->aspect = 1.0f;
    view->shot = shot;
    view->course = course;
    view->mode = 0;
    view->timer = 3 * VideoFrameRate;
    view->holdFrames = 3 * VideoFrameRate;
    view->step = 1;
    view->duration = 2 * VideoFrameRate;
    view->scale = 1.0f;
    view->forced = 0;
    view->reversed = 0;
    view->locked = 0;
    view->start = 0;
    view->end = 0;
    view->speed = 0.0f;
    view->offset = 0.0f;
    view->spring.reset(view->ratio);
    view->index = index;
    for (int i = 0; i < 128; ++i) {
        view->samples[i].position = 0.0f;
        view->samples[i].rate = 0.0f;
        view->samples[i].scale = 0.0f;
        view->samples[i].velocity = 0.0f;
        view->samples[i].target = 0.0f;
    }
    if (course && shot) {
        DesignerShot *current = view->shot;
        view->shotFlags = current->flags;
        view->shotMode = current->flags & 3;
        if (view->shotMode == 3) {
            initReplayCamera((ReplayCameraInit *)view, (ReplayCameraArg *)state);
            ((CameraSelector *)view)->select(current->index);
            view->mirrored = 0;
        }
    }
}

void startDesignerCamera(DesignerCameraState *camera, ReplayCameraArg *arg) {
    initReplayCamera(reinterpret_cast<ReplayCameraInit *>(camera), arg);
    camera->shotMode = 3;
    camera->shotFlags |= 0x10;
    camera->resetPending = 1;
    camera->setPreviousMode(1);
    camera->mirrored = 0;
    camera->mode = 0;
    camera->holdFrames = 3 * VideoFrameRate;
}

struct CameraSegment {
    char cameraPrefix[244];
    RaceCourse *course;
    char damperAndSpringState[2672 - 248];
    int index, lap;
};

struct CameraTravel {
    char shotHeader[56];
    float distance, progress;
    char positionHistory[48];
    int lap;
};

float cameraTravelDistance(CameraSegment *shot, CameraTravel *travel) {
    RaceCourse *course = shot->course;
    float offset = 0.0f;
    int lap = travel->lap;
    if (shot->index < 0) {
        if (lap < shot->lap) offset = course->cameraSpan() * course->length();
        return travel->distance + offset;
    }
    if (shot->lap != lap) offset = course->length();
    float progress = travel->progress;
    progress += shot->index * course->length();
    return progress + offset;
}

float designerPathRatio(CameraPath *path, int *clamped, float distance) __asm__("normalizeShotTimeRange__FUiUif");
int updateReplayMotion(void *camera, ShotRace *race, DrivingInput *input, ShotState *state, LoopIntervals *gaps)
    __asm__("updateMotion__13OnBoardCameraP8ShotRaceP12DrivingInputP9ShotState");

struct ZoomSpring {
    float value, target, velocity;

    void reset(float initial, float progress) __asm__("reset__14TrackingSpringf");
    float update(float input, float gain) __asm__("update__14TrackingSpringff");
};

// One frame of the camera's recent motion.
struct MotionSample {
    float heading, yaw, turn, zoom, error;
};

struct DesignerMotion {
    enum { FollowCar = 0xc, HoldZoom = 0x10 };
    enum { Path, OnBoardPath, OnBoard, Replay };
    enum { SampleCount = 128 };

    int dispatchPtr;
    short cameraMode, depthFlags;
    char baseHeader[56];
    float transform[16];
    float lens, previousLens, zoom;
    char viewVectors[68];
    float distance;
    int previousDistance, tracking, active, frame;
    float roll;
    char onboardState[152];
    CameraPath *path;
    int pathHeader;
    RotationDamperState yaw, pitch;
    ShotSpring shake;
    ZoomSpring zoomSpring;
    char damperTail[16];
    short zooming, leaning;
    float zoomScale, pitchLean, yawLean;
    ReturnSpring rollSpring;
    int target, lap;
    int mode, flags;
    short closing, duration;
    float ratio;
    unsigned char clamped, reversed, locked, restarted;
    MotionSample samples[SampleCount];

    int update(ShotRace *race, DrivingInput *input, ShotState *state, LoopIntervals *gaps);
};

static inline float turnRate(const RotationDamperState *damper) { return damper->velocity; }

// The blended shot position, or the first car's own when the path stays on it.
static inline void followedPosition(ShotState *state, int locked, float *x, float *y, float *z) {
    *x = state->position[0];
    *y = state->position[1];
    *z = state->position[2];
    if (locked) shotTargetPosition(state, 0, x, y, z);
}

int DesignerMotion::update(ShotRace *race, DrivingInput *input, ShotState *state, LoopIntervals *gaps) {
    int result = 1;
    int outside = 0, isReversed = 0;
    float roll;
    float progress = reinterpret_cast<ShotTransition *>(state)->progress();
    int onBoard = 0;
    int clamp = 0;
    if (!active) {
        result = 0;
        active = 1;
    }
    ++frame;
    CameraPath *path = this->path;
    for (int i = SampleCount - 1; i > 0; --i) samples[i] = samples[i - 1];
    int fixed = (flags & FollowCar) == 0;
    int lockTarget = flags >> 10;
    lockTarget &= 1;
    restarted = 0;
    if (mode != Replay && reinterpret_cast<CarPhysics *>(state->targets[0]->car)->inPitLane()) {
        startDesignerCamera(reinterpret_cast<DesignerCameraState *>(this), reinterpret_cast<ReplayCameraArg *>(state));
        tracking = 0;
        restarted = 1;
    }

    // The position along the path, then the zoom found there.
    float amount;
    switch (mode) {
    case OnBoard:
    case Replay:
    default:
        updateReplayMotion(this, race, input, state, gaps);
        amount = designerPathRatio(path, &clamp,
                                  cameraTravelDistance(reinterpret_cast<CameraSegment *>(this),
                                                       reinterpret_cast<CameraTravel *>(state)));
        clamped = clamp;
        this->ratio = amount;
        if (!(flags & HoldZoom)) zoom = path->zoom->evaluate(amount);
        break;
    case OnBoardPath:
        onBoard = 1;
    case Path: {
        float x, y, z;
        if ((flags & FollowCar) == 0) {
            float speed = path->speed;
            float frames = frame;
            amount = designerPathRatio(path, &clamp,
                                      cameraTravelDistance(reinterpret_cast<CameraSegment *>(this),
                                                           reinterpret_cast<CameraTravel *>(state)));
            if (speed >= 1.0f) {
                amount = frames / (speed * raceFramesPerSecond);
                if (amount < 0.0f) {
                    amount = 0.0f;
                    outside = 1;
                }
                if (amount > 1.0f) {
                    amount = 1.0f;
                    outside = 1;
                }
            } else {
                outside = clamp;
            }
            x = path->target[0]->evaluate(amount);
            y = path->target[1]->evaluate(amount);
            z = path->target[2]->evaluate(amount);
        } else {
            switch (state->mode) {
            case 0:
            case 1:
                followedPosition(state, lockTarget, &x, &y, &z);
                y += 0.4f;
                isReversed = 1;
                amount = designerPathRatio(path, &clamp,
                                          cameraTravelDistance(reinterpret_cast<CameraSegment *>(this),
                                                               reinterpret_cast<CameraTravel *>(state)));
                outside = clamp;
                if (!(gaps->span(state->first) < 0.0f)) isReversed = 0;
                break;
            default:
                x = y = z = 0.0f;
                amount = 0.0f;
                break;
            }
        }
        if (amount < 0.0f) {
            outside = 1;
            amount = 0.0f;
        }
        if (amount > 1.0f) {
            amount = 1.0f;
            outside = 1;
        }
        clamped = outside;
        reversed = isReversed;
        this->ratio = amount;
        float eyeX = path->eye[0]->evaluate(amount);
        float eyeY = path->eye[1]->evaluate(amount);
        float eyeZ = path->eye[2]->evaluate(amount);
        float dx = x - eyeX, dy = y - eyeY, dz = z - eyeZ;
        float pitch = courseCameraPitch(dx, dy, dz);
        float yaw = courseCameraYaw(dx, dy, dz);
        roll = this->roll + 0.0f;
        if (!fixed) roll += rollSpring.update();
        samples[0].heading = yaw;
        float range = EeMath::sqrt(dx * dx + dy * dy + dz * dz);
        closing = 1;
        if (duration < 2 * raceFramesPerSecond) {
            closing = 0;
            ++duration;
        }
        float previousRange = range;
        float oldX, oldY, oldZ;
        if (reinterpret_cast<ShotTransition *>(state)->savedPosition(&oldX, &oldY, &oldZ)) {
            float ox = oldX - eyeX, oy = oldY - eyeY, oz = oldZ - eyeZ;
            previousRange = EeMath::sqrt(ox * ox + oy * oy + oz * oz);
            if (range < previousRange) {
                closing = 1;
                duration = 0;
            }
        }

        if (flags & HoldZoom) amount = range * path->zoom->evaluate(0.0f);
        else amount = path->zoom->evaluate(amount);
        if (!fixed) {
            switch (state->flags) {
            case 0:
            case 4:
            case 5:
                break;
            case 1:
            case 2:
                if (state->mode == 1 && !lockTarget) {
                    // Widen until both cars fit, looking ahead as they approach.
                    float carX, carY, carZ;
                    shotTargetPosition(state, 0, &carX, &carY, &carZ);
                    float first = courseCameraYaw(carX - eyeX, carY - eyeY, carZ - eyeZ);
                    shotTargetPosition(state, 1, &carX, &carY, &carZ);
                    float second = courseCameraYaw(carX - eyeX, carY - eyeY, carZ - eyeZ);
                    float spread = fabs(shotHeadingDelta(first, second)) * 1.1f;
                    float ahead = range;
                    if (range < previousRange) {
                        ahead = range - (previousRange - range) * raceFramesPerSecond;
                        if (ahead < 1.0f) ahead = 1.0f;
                    }
                    float margin = courseCameraYaw(5.0f, 0.0f, -ahead);
                    spread += fabs(margin);
                    amount *= 0.5f;
                    float angle = 90.0f / amount;
                    if (angle < spread) {
                        amount = 90.0f / spread;
                        angle = 90.0f / amount;
                    }
                    if (angle > 70.0f) amount = 1.2857143f;
                }
                break;
            case 3: {
                float angle = 90.0f / amount;
                angle = angle * 2.0f + 5.0f;
                amount = 90.0f / angle;
                angle = 90.0f / amount;
                if (angle > 70.0f) amount = 1.2857143f;
                break;
            }
            }
        }
        if (amount > path->maxZoom) amount = path->maxZoom;
        if (amount < path->minZoom) amount = path->minZoom;
        if (path->maxZoom < path->minZoom) postTestMessage(race, "ERROR : zoom min-max value");

        float rate = 30.0f / amount;
        int snap = 0;
        int smooth = 1;
        if (state->flags == 3 || state->flags == 5) snap = 1;
        if (fixed) smooth = 0;
        if (result) {
            amount = zoomSpring.update(amount, progress);
            rate = 30.0f / amount;
            if (!fixed) {
                yaw = stepRotationDamper(&this->yaw, yaw, rate, 1.0f, snap);
                pitch = stepRotationDamper(&this->pitch, pitch, rate, 1.0f, snap);
            }
            float turn = turnRate(&this->yaw);
            if (turn >= 30.0f) turn = 30.0f;
            if (turn <= -30.0f) turn = -30.0f;
            shake.step(turn / 30.0f);
            if (rate > 5.0f) rate = 5.0f;
            if (!snap && !fixed)
                pitch += shotSpringGain(reinterpret_cast<unsigned int>(&shake)) / 3.0f * rate * turn / 30.0f;
        } else {
            float oldPitch = pitch, oldYaw = yaw;
            if (!lockTarget && !fixed) {
                float px, py, pz;
                if (reinterpret_cast<ShotTransition *>(state)->savedPosition(&px, &py, &pz)) {
                    dx = px - eyeX;
                    dy = py - eyeY;
                    dz = pz - eyeZ;
                    oldPitch = courseCameraPitch(dx, dy, dz);
                    oldYaw = courseCameraYaw(dx, dy, dz);
                }
            }
            if (!fixed && leaning) {
                oldPitch += pitchLean;
                oldYaw += yawLean;
            }
            shake.reset();
            yaw = resetRotationDamper(&this->yaw, yaw, oldYaw, rate, 0, 1.0f);
            pitch = resetRotationDamper(&this->pitch, pitch, oldPitch, rate, smooth, 1.0f);
            if (zooming) amount = zoomScale;
            zoomSpring.reset(amount, progress);
        }
        lens = 1.0f;
        distance = range;
        zoom = amount;
        samples[0].zoom = amount;
        samples[0].error = fabs(shotHeadingDelta(yaw, samples[0].heading));
        samples[0].yaw = yaw;
        samples[0].turn = turnRate(&this->yaw);

        int enabled = disableInterrupts();
        pglPushMatrix();
        pglLoadIdentity();
        if (onBoard) {
            updateReplayMotion(this, race, input, state, gaps);
            pglLoadMatrix(transform);
        }
        pglRotateZ(roll);
        pglRotateX(pitch);
        gt2k_menu::setCameraParamFloat(yaw);
        translateModel(-eyeX, -eyeY, -eyeZ);
        pglStoreMatrix(transform);
        pglPopMatrix();
        if (enabled) EI();
        break;
    }
    }

    int depth = 0;
    if (path->depth[0] > 0.0f) depth = 0x2000;
    if (path->depth[1] > 0.0f) depth |= 0x4000;
    if (path->depth[2] > 0.0f) depth |= 0x8000;
    depthFlags = depth;
    switch (mode) {
    case Path:
        break;
    case OnBoardPath:
    case Replay:
        if (state->changed) tracking = 0;
        break;
    }
    return result;
}

void ShotSelection::updateShot(int car, int, int) {
    reinterpret_cast<OnBoardCamera *>(this)->OnBoardCamera::updateView(reinterpret_cast<CameraTarget *>(car));
}

int ShotSelection::resolvedMode() {
    int result = 3;
    if (mode == 3)
        result = evaluateMode();
    return result;
}

unsigned long designerCameraFlags(unsigned int camera) {
    return reinterpret_cast<const DesignerMotion *>(camera)->depthFlags;
}

float ShotSelection::weight() {
    float result = 0.0f;
    if (range) {
        result = 1.0f;
        if (mode != 3)
            result = range->weight;
    }
    return result;
}

int ShotSelection::selectedIndex() {
    int result = -1;
    if (mode == 3)
        result = index;
    return result;
}

unsigned long designerCameraIsStandardShot(unsigned int camera) {
    return reinterpret_cast<const DesignerView *>(camera)->shotMode != 3;
}

unsigned long designerCameraHasNoShot(unsigned int camera) {
    return reinterpret_cast<const DesignerView *>(camera)->shotMode == 0;
}

int shotChangeReason(int active, int forced, float ratio, int kind, int reversed, int locked) {
    int reason = 0;
    switch (kind) {
    case 0:
    case 3:
    case 5:
        reason = forced ? 2 : 0;
        break;
    default:
        if (active && !locked) {
            if (reversed) {
                if (ratio < 0.1f) reason = 1;
            } else {
                if (ratio > 0.9f) reason = 1;
            }
            if (forced) reason = 2;
        } else {
            reason = forced != 0;
        }
        break;
    }
    return reason;
}

int designerShotChange(DesignerView *view, void *target, int kind) {
    int reason = 0;
    int active = view->shotFlags >> 10;
    active &= 1;
    int forced = view->forced;
    int locked = view->locked;
    float ratio = view->ratio;
    if (!view->shot) return 2;
    if (locked && ((OnBoardView *)view)->updateView(target)) return 2;
    switch (view->mode) {
    case 2:
        if (active && !locked) {
            reason = shotChangeReason(active, forced, ratio, kind, view->reversed, 0);
            break;
        }
        if (view->timer) break;
        reason = shotChangeReason(active, forced, ratio, kind, view->reversed, locked);
        break;
    case 1:
        reason = view->timer ? 0 : 2;
        break;
    case 3:
        reason = view->timer ? 0 : 2;
        if (!forced) break;
    case 0:
        reason = shotChangeReason(active, forced, ratio, kind, view->reversed, locked);
        break;
    }
    return reason;
}

unsigned long designerCameraTimerExpired(unsigned int camera) {
    return (long)reinterpret_cast<const DesignerView *>(camera)->holdFrames < 1;
}

int ShotSelection::outside(int car, ShotSample *sample) {
    int result = 0;
    if (disabled || (flags & 0x400))
        result = sample->valid;
    else if (sample->valid) {
        if (sample->distance < range->start)
            result = 1;
        else if (sample->distance > range->end)
            result = 1;
    }
    return result;
}

unsigned long designerCameraCutFlag(unsigned int camera) {
    return reinterpret_cast<const DesignerMotion *>(camera)->restarted;
}

struct DesignerTarget {
    char prefix[100];
    float x, y, z;
};

extern "C" int outsideDesignerView(DesignerView *view, DesignerTarget *target) {
    DesignerShot *shot = view->shot;
    if (!shot) return 0;
    if (!view->frame) return 0;
    if (view->locked) return 0;
    if (view->shotMode == 3) return 0;
    int outside = 0;
    float x = target->x, y = target->y, z = target->z;
    float yaw = view->yaw, pitch = view->pitch, zoom = view->zoom;
    float dx = x - shot->eye[0]->evaluate(view->ratio);
    float dy = y - shot->eye[1]->evaluate(view->ratio);
    float dz = z - shot->eye[2]->evaluate(view->ratio);
    pitch = fabs(shotHeadingDelta(pitch, courseCameraPitch(dx, dy, dz)));
    yaw = fabs(shotHeadingDelta(yaw, courseCameraYaw(dx, dy, dz)));
    if (zoom > 0.0f) zoom = 90.0f / zoom;
    else zoom = 1.0f;
    if (yaw > zoom * 2.0f) outside = 1;
    if (pitch > zoom * 1.5f) outside = 1;
    return outside;
}

void applyOnBoardFrustum(ZoomProjection *camera, const float *p) {
    float zoom = camera->zoom;
    setCameraFrustum(p[0], p[1], p[3], p[2], p[4] * 0.70020753f * zoom, p[5], p[6] * zoom);
    applyCameraMipmapLod(camera, camera->zoom);
}

void applyDesignerCameraMatrix(unsigned int camera, unsigned long, uint128_t) {
    pglMultiplyMatrix(reinterpret_cast<const DesignerMotion *>(camera)->transform);
}

struct DesignerCameraSprings {
    unsigned char prefix[2664];
    ReturnSpring spring;

    void resetSpring(float initial);
};

void DesignerCameraSprings::resetSpring(float initial) {
    spring.reset(initial);
}

void ShotSelection::setOffsets(float horizontal, float vertical) {
    hasOffsets = 1;
    horizontalOffset = horizontal;
    verticalOffset = vertical;
}

void ShotSelection::setOverride(float value) {
    hasOverride = 1;
    overrideValue = value;
}

unsigned long designerCameraShotKind(unsigned int camera) {
    return reinterpret_cast<const DesignerView *>(camera)->shotMode;
}

unsigned long designerCameraShotFlags(unsigned int camera) {
    return reinterpret_cast<const DesignerView *>(camera)->index;
}

unsigned long designerCameraCoursePtr(unsigned int camera) {
    return (int)reinterpret_cast<const DesignerView *>(camera)->shot;
}

unsigned long designerCameraSubFlag(unsigned int camera) {
    return reinterpret_cast<const DesignerView *>(camera)->locked;
}

unsigned long designerCameraCanCut(void) {
    return 0;
}

unsigned long designerCameraTransitionFlag(unsigned int camera) {
    return reinterpret_cast<const DesignerView *>(camera)->forced;
}

int ShotSelection::inTransition() const {
    return transition != 0;
}

unsigned long designerCameraShotIndex(unsigned int camera) {
    return reinterpret_cast<const DesignerView *>(camera)->target;
}

__asm__(".comm __ti14DesignerCamera,12,8");

extern "C" {
extern int __ti14DesignerCamera[3];

void *designerCameraTypeInfo(void) __asm__("__tf14DesignerCamera");

void slot___tf14DesignerCamera() __asm__("__tf14DesignerCamera");
void slot_releaseDualCamera__FPPCii() __asm__("releaseDualCamera__FPPCii");
void slot_raceCameraBaseNoop() __asm__("raceCameraBaseNoop");
void slot_applyDesignerCameraMatrix__FUiUlUI80() __asm__("applyDesignerCameraMatrix__FUiUlUI80");
void slot_readVariableCameraPosX__FUi() __asm__("readVariableCameraPosX__FUi");
void slot_readVariableCameraPosY__FUi() __asm__("readVariableCameraPosY__FUi");
void slot_readVariableCameraPosZ__FUi() __asm__("readVariableCameraPosZ__FUi");
void slot_cameraBaseStoreProjectionMatrix() __asm__("cameraBaseStoreProjectionMatrix");
void slot_cameraBaseStoreViewMatrix() __asm__("cameraBaseStoreViewMatrix");
void slot_initReplayCamera__FP16ReplayCameraInitP15ReplayCameraArg() __asm__("initReplayCamera__FP16ReplayCameraInitP15ReplayCameraArg");
void slot_resolvedMode__13ShotSelection() __asm__("resolvedMode__13ShotSelection");
void slot_designerCameraFlags__FUi() __asm__("designerCameraFlags__FUi");
void slot_applyOnBoardFrustum__FP14ZoomProjectionPCf() __asm__("applyOnBoardFrustum__FP14ZoomProjectionPCf");
void slot_update__14DesignerMotionP8ShotRaceP12DrivingInputP9ShotStateP13LoopIntervals() __asm__("update__14DesignerMotionP8ShotRaceP12DrivingInputP9ShotStateP13LoopIntervals");
void slot_selectedIndex__13ShotSelection() __asm__("selectedIndex__13ShotSelection");
void slot_designerCameraIsStandardShot__FUi() __asm__("designerCameraIsStandardShot__FUi");
void slot_designerShotChange__FP12DesignerViewPvi() __asm__("designerShotChange__FP12DesignerViewPvi");
void slot_outside__13ShotSelectioniP10ShotSample() __asm__("outside__13ShotSelectioniP10ShotSample");
void slot_designerCameraTimerExpired__FUi() __asm__("designerCameraTimerExpired__FUi");
void slot_inTransition__C13ShotSelection() __asm__("inTransition__C13ShotSelection");
void slot_designerCameraTransitionFlag__FUi() __asm__("designerCameraTransitionFlag__FUi");
void slot_designerCameraCanCut__Fv() __asm__("designerCameraCanCut__Fv");
void slot_weight__13ShotSelection() __asm__("weight__13ShotSelection");
void slot_designerCameraCutFlag__FUi() __asm__("designerCameraCutFlag__FUi");
void slot_updateShot__13ShotSelectioniii() __asm__("updateShot__13ShotSelectioniii");
void slot_setupDesignerView__FP12DesignerViewP9ShotStateiP10RaceCourseP12DesignerShoti() __asm__("setupDesignerView__FP12DesignerViewP9ShotStateiP10RaceCourseP12DesignerShoti");
}

extern const VirtualSlot dualCameraDispatch[] = {
    VIRTUAL_SLOT(__tf14DesignerCamera),
    VIRTUAL_SLOT(releaseDualCamera__FPPCii),
    VIRTUAL_SLOT(raceCameraBaseNoop),
    VIRTUAL_SLOT(applyDesignerCameraMatrix__FUiUlUI80),
    VIRTUAL_SLOT(readVariableCameraPosX__FUi),
    VIRTUAL_SLOT(readVariableCameraPosY__FUi),
    VIRTUAL_SLOT(readVariableCameraPosZ__FUi),
    VIRTUAL_SLOT(cameraBaseStoreProjectionMatrix),
    VIRTUAL_SLOT(cameraBaseStoreViewMatrix),
    VIRTUAL_SLOT(initReplayCamera__FP16ReplayCameraInitP15ReplayCameraArg),
    VIRTUAL_SLOT(resolvedMode__13ShotSelection),
    VIRTUAL_SLOT(designerCameraFlags__FUi),
    VIRTUAL_SLOT(applyOnBoardFrustum__FP14ZoomProjectionPCf),
    VIRTUAL_SLOT(update__14DesignerMotionP8ShotRaceP12DrivingInputP9ShotStateP13LoopIntervals),
    VIRTUAL_SLOT(selectedIndex__13ShotSelection),
    VIRTUAL_SLOT(designerCameraIsStandardShot__FUi),
    VIRTUAL_SLOT(designerShotChange__FP12DesignerViewPvi),
    VIRTUAL_SLOT(outside__13ShotSelectioniP10ShotSample),
    VIRTUAL_SLOT(designerCameraTimerExpired__FUi),
    VIRTUAL_SLOT(inTransition__C13ShotSelection),
    VIRTUAL_SLOT(designerCameraTransitionFlag__FUi),
    VIRTUAL_SLOT(designerCameraCanCut__Fv),
    VIRTUAL_SLOT(weight__13ShotSelection),
    VIRTUAL_SLOT(designerCameraCutFlag__FUi),
    VIRTUAL_SLOT(updateShot__13ShotSelectioniii),
    VIRTUAL_SLOT(setupDesignerView__FP12DesignerViewP9ShotStateiP10RaceCourseP12DesignerShoti),
};

extern "C" void *designerCameraTypeInfo(void) {
    if (!__ti14DesignerCamera[0]) {
        callOnBoardCameraTypeInfo();
        __rtti_si(__ti14DesignerCamera, "14DesignerCamera", __ti13OnBoardCamera);
    }
    return __ti14DesignerCamera;
}
