#include "core/camera/camera_motion.h"
#include "core/camera/onboard_camera.h"
#include "core/camera/onboard_view.h"
#include "core/camera/shot_bank.h"
#include "core/camera/shot_selection.h"
#include "core/camera/shot_transition.h"
#include "core/camera/view_volume.h"
#include "core/camera/zoom_projection.h"
#include "core/camera/zoom_projection_types.h"
#include "core/graphics/pgl_matrix.h"
#include "core/menu/interrupt_lock.h"
#include "core/race/car_physics.h"
#include "core/race/driving_input.h"
#include "core/race/map_car.h"
#include "core/race/r5900_math.h"
#include "core/race/rigid_body.h"
#include "core/system/pdistd_random.h"
#include "core/system/virtual_slot.h"
#include <new>
#include "core/system/unit_arena_64.h"
#include "core/race/race_camera_base.h"
#include "core/system/rtti_runtime.h"

#ifndef EE_UINT128_TYPEDEF
#define EE_UINT128_TYPEDEF
typedef unsigned int uint128_t __attribute__((mode(TI)));
#endif

extern "C" {
void *constructVariableCameraBase(void *camera);
void destroyVariableCameraBase(void *camera, int flags);
void *__tf18VariableCameraBase(void);
extern int __ti18VariableCameraBase[3];
}

float interpolateHeadingFilter(const MapCar *car, float t);
float interpolateHeadingVelocity(const MapCar *car, float t);
void selectOnBoardCameraView(unsigned int camera, unsigned int index);

struct TrackShot {
    unsigned char poseAndZoom[28];
    int flags;
    unsigned char rest[32];
};

struct TrackShotList {
    unsigned char prefix[104];
    int count;
    TrackShot *shots;
};

struct TrackShotSet {
    int header;
    TrackShotList *list;
};

struct TrackShotCourse {
    unsigned char carState[4600];
    TrackShotSet *set;
};

struct TrackShotCamera {
    unsigned char viewBase[256];
    int index;
    unsigned char fovAndMirror[5];
    unsigned mirrored : 8;
    unsigned char motionState[82];
    TrackShotCourse *course;
};

int isTrackShotBlocked(int index, int mask) __asm__("onBoardCameraIsShotBlocked__Fv");
void findNextTrackShot(TrackShotCamera *camera, int step, int mask) __asm__("searchNextTrackShot");

struct OnBoardCameraState {
    const VirtualSlot *dispatch;
    signed char mode, previousMode;
    unsigned char viewHeader[250];
    int index;
    float angle;
    unsigned char viewFlags[2];
    unsigned char flag;
    unsigned char canCut;
    unsigned char motionSprings[24];
    unsigned seed;
    unsigned char shakeState[52];
    int target;
};

struct ReplayCameraInit {
    unsigned char viewHeader[128];
    float lens;
    float previousLens;
    float zoom;
    unsigned char viewVectors[208 - 140];
    float scale;
    unsigned char scaleTracking[220 - 212];
    int frame;
    float previousFrame;
    float roll;
    unsigned char courseTiming[256 - 232];
    void *shotSlot;
    float fov;
    unsigned char mirrored;
    unsigned char shotMirrored;
    unsigned char selectable;
    unsigned char showsBonnet;
    DampedInput inputA;
    DampedInput inputB;
    unsigned char seedStorage[4];
    unsigned int tripleA[3];
    unsigned int tripleB[3];
    unsigned char joltAndSpeed[348 - 320];
    void *targetPtr;
    int targetIndex;
};

struct ReplayCameraArg {
    unsigned char shotHeader[8];
    short index;
    unsigned char modeHeader[24 - 10];
    void *ptr;
};

extern const VirtualSlot onBoardCameraDispatch[];

static inline float exactAbs(float value) {
    __asm__ volatile("abs.s %0, %1" : "=f"(value) : "f"(value));
    return value;
}

static inline const SceneCar *sceneCar(const MapCar *car, int index) {
    BodyScene *scene = reinterpret_cast<BodyScene *>(reinterpret_cast<char *>(car->clock) + 0xbbb4);
    return &scene->cars[index];
}

void resetTriple(unsigned *p) {
    p[1] = 0;
    p[0] = 0;
    p[2] = 0;
}

void CameraShake::retarget(unsigned *seed) {
    pdistd::nextRandom(seed);
    if (pdistd::randFloat01(seed) < 0.4f) {
        pdistd::nextRandom(seed);
        target = pdistd::randFloat01(seed) * 256.0f - 128.0f;
    }
}

float cameraShakeClampedLevel(unsigned int shakePtr) {
    float level;

    level = reinterpret_cast<const CameraShake *>(shakePtr)->value * 0.0078125f;
    if (level < -1.0f) {
        level = -1.0f;
    }
    if (1.0f < level) {
        level = 1.0f;
    }
    return level;
}

void CameraShake::advance(unsigned *seed, float strength) {
    retarget(seed);
    velocity += (strength * (target - value) + velocity * -10.0f) / raceFramesPerSecond;
    value += velocity / raceFramesPerSecond;
}

OnBoardCameraState *initOnBoardCamera(OnBoardCameraState *camera) {
    constructVariableCameraBase(camera);
    camera->dispatch = onBoardCameraDispatch;
    camera->seed = 0x87654321;
    camera->angle = 60.0f;
    camera->target = 0;
    camera->index = 0;
    camera->mode = 0;
    camera->previousMode = 0;
    return camera;
}

extern "C" void releaseOnBoardCamera(void *camera, int flags) {
    OnBoardCameraState *state = reinterpret_cast<OnBoardCameraState *>(camera);
    state->dispatch = onBoardCameraDispatch;
    destroyVariableCameraBase(camera, flags);
}

void initReplayCamera(ReplayCameraInit *cam, ReplayCameraArg *arg) {
    cam->targetPtr = 0;
    cam->shotSlot = 0;
    cam->selectable = 1;
    cam->mirrored = 0;
    cam->showsBonnet = 0;
    cam->shotMirrored = 0;
    cam->targetPtr = arg->ptr;
    cam->targetIndex = arg->index;
    reinterpret_cast<CameraSelector *>(cam)->select(0);
    cam->lens = 1.0f;
    cam->zoom = 1.0f / raceTangent(cam->fov * 0.5f * 6.2831855f / 360.0f);
    cam->roll = 0.0f;
    float zero = cam->roll;
    cam->frame = 0;
    cam->scale = 100.0f;
    cam->inputA.reset(zero, zero);
    cam->inputB.reset(zero, zero);
    resetTriple(cam->tripleA);
    resetTriple(cam->tripleB);
}

#define degrees(radians) ((radians) * 57.29578f)
#define poseDegrees(radians) ((radians) * 57.295776f)
#define metresPerSecond(kmh) ((kmh) * 1000.0f / 3600.0f)

struct CameraMountName {
    int id;
    const char *name;
};

extern const CameraMountName onBoardCameraMountNames[] = {
    { 0, "Driver" },
    { 1, "Chase" },
    { 2, "reserved" },
    { 3, "Mirror-L" },
    { 4, "Mirror-R" },
    { 5, "Nose" },
    { 6, "Option-3" },
    { 7, "Roof" },
    { 8, "Back" },
    { 9, "Tail" },
    { 10, "Side-L" },
    { 11, "Side-R" },
    { 12, "Option-4" },
    { 13, "Option-5" },
    { 14, "FrontWheel-L" },
    { 15, "FrontWheel-R" },
    { 16, "RearWheel-L" },
    { 17, "RearWheel-R" },
    { 18, "Option-1" },
    { 19, "Option-2" },
    { -1, "" },
};

extern const int onBoardCameraMountCount = sizeof(onBoardCameraMountNames) / sizeof(onBoardCameraMountNames[0]) - 1;

struct CameraMount {
    float x, y, z;
    int outside;
};
static const CameraMount onBoardMounts[5] = {
    { 0.0f, -0.8f, 0.0f, 0 },
    { 0.0f, -1.5f, -6.0f, 1 },
    { 0.0f, -1.5f, -6.0f, 1 },
    { 0.0f, -0.8f, 0.0f, 0 },
    { 0.0f, -0.8f, 0.0f, 0 },
};

int OnBoardCamera::updateMotion(ShotRace *, DrivingInput *input, ShotState *state) {
    float speedSquared = 1.0f;
    int result = 1;
    MapCar *car = sequence->car;
    int control = 1;
    unsigned pressed = 0;
    int rear = 0;
    if (input) {
        pressed = input->pressed();
        control = input->paused;
        rear = (input->buttons() & RearView) != 0;
    }

    float vx, vy, vz;
    if (reinterpret_cast<ShotTransition *>(state)->savedPosition(&vx, &vy, &vz)) {
        float x, y, z;
        shotTargetPosition(state, 0, &x, &y, &z);
        vx = (x - vx) * raceFramesPerSecond;
        vy = (y - vy) * raceFramesPerSecond;
        vz = (z - vz) * raceFramesPerSecond;
        speedSquared = vx * vx + vy * vy + vz * vz;
    }

    if (!frame) {
        result = 0;
        frame = 1;
        sway.reset(0.0f, car->state.f_4c8 * 0.5f);
        heave.reset(0.0f, car->state.f_4cc * 2.0f);
        resetTriple(reinterpret_cast<unsigned *>(&pitchShake));
        resetTriple(reinterpret_cast<unsigned *>(&yawShake));
        yawJolt.reset(0.0f, 0.0f);
        pitchJolt.reset(0.0f, 0.0f);
    }
    sway.advance(car->state.f_4c8 * 0.5f);
    heave.advance(car->state.f_4cc * 2.0f);
    speedRatio = 0.0f;

    if (selectedIndex() == 0) {
        float slip = 0.0f;
        for (int i = 0; i < 4; ++i) {
            slip += exactAbs(car->state.wheels[i].slipInput * 0.3f);
            slip += exactAbs(car->state.orientation[i].slipAngle / 1.5707964f);
        }
        if (slip < 0.0f) slip = 0.0f;
        if (slip > 3.0f) slip = 3.0f;
        float strength = slip * 115.0f / 3.0f;
        pitchShake.advance(&seed, strength);
        yawShake.advance(&seed, strength);
        float speed = eeSqrtf(speedSquared);
        if (speed < metresPerSecond(10.0f)) speed = metresPerSecond(10.0f);
        if (speed > metresPerSecond(120.0f)) speed = metresPerSecond(120.0f);
        speedRatio = speed / metresPerSecond(120.0f);
        pdistd::nextRandom(&seed);
        if (pdistd::randFloat01(&seed) < 0.5f) {
            pdistd::nextRandom(&seed);
            yawJolt.advance((pdistd::randFloat01(&seed) - 0.5f) * slip * 250.0f);
            pdistd::nextRandom(&seed);
            pitchJolt.advance((pdistd::randFloat01(&seed) - 0.5f) * slip * 250.0f);
        } else {
            yawJolt.advance(0.0f);
            pitchJolt.advance(0.0f);
        }
    } else {
        const float limit = metresPerSecond(80.0f) * metresPerSecond(80.0f);
        float excess = speedSquared - metresPerSecond(10.0f) * metresPerSecond(10.0f);
        if (excess < 0.0f) excess = 0.0f;
        if (excess > limit) excess = limit;
        float strength = excess * 115.0f / limit;
        pitchShake.advance(&seed, strength);
        yawShake.advance(&seed, strength);
    }

    switch (control) {
    case 0:
        if (pressed & SwitchMount) {
            if (++index >= 2) index = 0;
            tracking = 0;
        }
        break;
    case 1:
    case 2:
    case 3:
        if (!selectable) break;
        if (sequence->scene->list->count <= 5) {
            reinterpret_cast<CameraSelector *>(this)->select(0);
        } else if (pressed & NextShot) {
            findNextTrackShot(reinterpret_cast<TrackShotCamera *>(this), 1, OnBoardShot);
            tracking = 0;
        } else if (pressed & PreviousShot) {
            findNextTrackShot(reinterpret_cast<TrackShotCamera *>(this), -1, OnBoardShot);
            tracking = 0;
        }
        break;
    }

    int previous = mirrored;
    mirrored = 0;
    if (rear) mirrored = 1;
    if (previous != mirrored) tracking = 0;
    showsBonnet = 0;
    if (!selectedIndex() && !mirrored) showsBonnet = 1;

    int enabled = disableInterrupts();
    pglPushMatrix();
    pglLoadIdentity();
    updateView(state->targets[0]);
    pglStoreMatrix(transform);
    pglPopMatrix();
    if (enabled) EI();
    return result;
}

// Loads the view of the car from its selected mount or shot, with the lens that goes with it.
void OnBoardCamera::updateView(CameraTarget *target) {
    CameraSequence *view = reinterpret_cast<CameraSequence *>(target);
    MapCar *car = view->car;
    float x = car->positionX(0.0f);
    float y = car->positionY(0.0f);
    float z = car->positionZ(0.0f);
    switch (selectedIndex()) {
    case 0:
        pglRotateX(pitchJolt.level() * 8.0f * speedRatio);
        gt2k_menu::setCameraParamFloat(yawJolt.level() * 2.0f * speedRatio);
        // fall through
    case 1: {
        CameraShotList *list = view->scene->list;
        if (list->count >= 2) {
            CameraShot *shot = &list->shots[selectedIndex()];
            translateModel(shot->x, shot->y, shot->z);
        } else {
            const CameraMount *mount = &onBoardMounts[selectedIndex()];
            translateModel(mount->x, mount->y, mount->z);
        }
        float heading = car->heading(0.0f);
        float pitch = car->pitch(0.0f);
        float roll = car->roll(0.0f);
        if (selectedIndex() > 0) {
            heading -= interpolateHeadingFilter(car, 0.0f);
            pitch -= interpolateHeadingVelocity(car, 0.0f);
            roll = 0.0f;
        }
        if (mirrored) {
            heading += 3.1415927f;
            pitch = -pitch;
            roll = -roll;
        }
        pglRotateZ(degrees(roll));
        pglRotateX(degrees(-pitch));
        gt2k_menu::setCameraParamFloat(degrees(-heading));
        translateModel(-x, -y, -z);
        scale = 100.0f;
        zoom = 1.0f / raceTangent(fov * 0.5f * 6.2831855f / 360.0f);
        break;
    }
    default: {
        CameraShotList *list = view->scene->list;
        CameraShot *shot = &list->shots[selectedIndex()];
        if (!(shot->flags & CameraShot::Steady)) {
            pglRotateX(pitchShake.level());
            gt2k_menu::setCameraParamFloat(yawShake.level() * 0.8f);
            x += sway.level();
            y += heave.level();
        }
        pglRotateZ(shot->roll);
        pglRotateX(shot->pitch);
        gt2k_menu::setCameraParamFloat(shot->angle);
        translateModel(shot->x, shot->y, shot->z);
        float heading = car->heading(0.0f);
        float pitch = car->pitch(0.0f);
        float roll = car->roll(0.0f);
        pglRotateZ(degrees(roll));
        pglRotateX(degrees(-pitch));
        gt2k_menu::setCameraParamFloat(degrees(-heading));
        translateModel(-x, -y, -z);
        scale = 100.0f;
        zoom = shot->zoom;
        break;
    }
    }
}

int ShotSelection::evaluateMode() {
    int result = 0;
    switch (dispatch->mode((char *)this + dispatch->adjust)) {
    case 0: break;
    case 1: result = 2; break;
    default: if (enabled) result = 1;
    }
    return result;
}

unsigned long cameraStubReturnZeroOne(void) { return 0; }

extern "C" void applyShotFrustum(ZoomProjection *camera, const float *frustum) {
    applyZoom(camera, frustum);
}

void applyOnBoardCameraMatrix(unsigned int camera, unsigned long, uint128_t) {
    pglMultiplyMatrix(reinterpret_cast<const OnBoardCamera *>(camera)->transform);
}

void CameraSelector::select(int value) {
    reinterpret_cast<OnBoardCamera *>(this)->index = value;
    if (sequence)
        selectOnBoardCameraView((unsigned)this, value);
}

void CameraSelector::selectPair(int value) {
    if (value >= 2)
        value = 0;
    select(value);
}

unsigned long onBoardCameraShotCount(unsigned int camera) {
    return reinterpret_cast<const OnBoardCamera *>(camera)->sequence->scene->list->count;
}

// Sides of the car a camera stands on, by 45-degree sector.
enum { FrontSide = 1, RearSide = 2, LeftSide = 4, RightSide = 8 };
long shotDirectionMasks[10] = {
    FrontSide, FrontSide | RightSide, RightSide, RearSide | RightSide, RearSide,
    RearSide | LeftSide, LeftSide, FrontSide | LeftSide, FrontSide, FrontSide | RightSide,
};

int CameraSelector::carMask(int index) {
    CameraShotList *list = sequence->scene->list;
    if (index >= list->count) return 0;
    switch (index) { case 0: case 1: return 1; }
    CameraShot *shot = list->shots + index;
    float angle = normalizeShotHeading(shot->angle);
    int sector = (int)(angle + 22.5f) / 45;
    if (sector > 8) sector = 8;
    return (int)shotDirectionMasks[sector];
}

int CameraSelector::pairChoices(ShotRace *race, int index, int *out, int size, int mask, int type) {
    ShotGrid *grid = race->grid;
    CameraShotList *list = sequence->scene->list;
    int total = list->count;
    if (index < 0) return 0;
    if (index >= grid->count) return 0;
    MapCar *other = reinterpret_cast<CameraSequence *>(grid->cars[index])->car;
    MapCar *car = sequence->car;
    float dx = other->positionX(0.0f) - car->positionX(0.0f);
    float dy = other->positionY(0.0f) - car->positionY(0.0f);
    float dz = other->positionZ(0.0f) - car->positionZ(0.0f);
    float bearing = 360.0f - normalizeShotHeading(courseCameraYaw(dx, dy, dz));
    float angle = shotHeadingDelta(normalizeShotHeading(car->heading(0.0f) * 57.29578f), bearing);
    if (angle < 0.0f) angle += 360.0f;
    int sector = (int)(angle + 22.5f) / 45;
    if (sector > 8) sector = 8;
    int direction = (int)shotDirectionMasks[sector];
    int count = 0;
    for (int i = 2; i < total; ++i) {
        if (carMask(i) == direction && count < size) {
            CameraShot *shot = list->shots + i;
            int flags = shot->flags;
            if (((flags & mask) || !mask) && (flags & type) == type) {
                *out++ = i;
                ++count;
            }
        }
    }
    return count;
}

int CameraSelector::choices(int car, int *out, int size, int mask, int type) {
    int count = 0;
    CameraShotList *list = sequence->scene->list;
    int total = list->count;
    for (int i = 2; i < total; ++i) {
        if ((carMask(i) & car) && count < size) {
            CameraShot *shot = list->shots + i;
            int flags = shot->flags;
            if ((flags & mask) && (flags & type) == type) {
                *out++ = i;
                ++count;
            }
        }
    }
    return count;
}

int ViewVolume::contains(const float *point) {
    for (int i = 0; i < 6; ++i) {
        ViewPlane &p = planes[i];
        if (p.x * point[0] + p.y * point[1] + p.z * point[2] + p.offset > 0.0f)
            return 0;
    }
    return 1;
}

float CameraDirection::dot(const CameraDirection &other) const {
    return x * other.x + y * other.y + z * other.z;
}

// Shots from this index on are mounted outside the car.
enum { FirstOutsideShot = 5 };

// Whether the shot has left the course or entered another car.
int OnBoardView::updateView(void *target) {
    static const float normals[6][4] __asm__("normals.54") = {
        {0.0f, 0.0f, -1.0f, 0.0f}, {-1.0f, 0.0f, 0.0f, 0.0f},
        {0.0f, 0.0f, 1.0f, 0.0f}, {1.0f, 0.0f, 0.0f, 0.0f},
        {0.0f, 1.0f, 0.0f, 0.0f}, {0.0f, -1.0f, 0.0f, 0.0f}
    };
    OnBoardCamera *camera = reinterpret_cast<OnBoardCamera *>(this);
    ShotRace *race = static_cast<ShotRace *>(target);
    if (!camera->sequence) return 0;
    int shotIndex = camera->selectedIndex();
    CameraShot *shot = &camera->sequence->scene->list->shots[shotIndex];
    MapCar *car = camera->sequence->car;
    float x = car->positionX(0.0f);
    float y = car->positionY(0.0f);
    float z = car->positionZ(0.0f);
    if (shotIndex < FirstOutsideShot) return 0;

    float origin[4];
    {
        int enabled = disableInterrupts();
        pglPushMatrix();
        pglLoadIdentity();
        translateModel(shot->x, shot->y, shot->z);
        pglRotateZ(degrees(car->roll(0.0f)));
        pglRotateX(degrees(-car->pitch(0.0f)));
        gt2k_menu::setCameraParamFloat(degrees(-car->heading(0.0f)));
        translateModel(-x, -y, -z);
        pglInvertRigidMatrix();
        origin[0] = 0.0f;
        origin[1] = 0.0f;
        origin[2] = 0.0f;
        origin[3] = 1.0f;
        projectParticle(origin, origin);
        pglPopMatrix();
        if (enabled) EI();
    }

    float eye[3];
    float plane[4];
    int hint = -1;
    eye[0] = origin[0];
    eye[1] = origin[1];
    eye[2] = origin[2];
    race->course->normal(eye, &hint, plane);
    int obstructed = 0;
    if (hint < 0) obstructed = 1;

    int enabled = disableInterrupts();
    pglPushMatrix();
    for (int i = 0; i < race->carCount(); ++i) {
        if (i == camera->carIndex) continue;
        const SceneCar *other = sceneCar(reinterpret_cast<CameraSequence *>(race->car(i))->car, i);
        const CarPose *pose = &other->pose;
        float front = other->front + 0.04f;
        float rear = other->rear + 0.04f;
        float halfWidth = other->halfWidth + 0.05f;
        pglLoadIdentity();
        translateModel(pose->x, pose->height, -pose->y);
        gt2k_menu::setCameraParamFloat(poseDegrees(pose->yaw));
        ViewVolume volume;
        float corners[6][4] = {
            {halfWidth, 1.0f, -front, 1.0f}, {-halfWidth, 1.0f, -front, 1.0f},
            {-halfWidth, 1.0f, rear, 1.0f}, {halfWidth, 1.0f, rear, 1.0f},
            {0.0f, 1.0f, 0.0f, 1.0f}, {0.0f, 0.0f, 0.0f, 1.0f}
        };
        float points[6][4];
        int j;
        for (j = 0; j < 6; ++j) projectParticle(points[j], corners[j]);
        for (j = 0; j < 6; ++j) {
            projectParticle(&volume.planes[j].x, normals[j]);
            volume.planes[j].offset = -reinterpret_cast<CameraDirection *>(&volume.planes[j])->dot(
                *reinterpret_cast<CameraDirection *>(points[j]));
        }
        if (volume.contains(eye)) obstructed = 1;
    }
    pglPopMatrix();
    if (enabled) EI();
    return obstructed;
}

// Whether the camera of one car sits inside the body of another.
int onboardTracksCar(ShotView *view, ShotRace *, CameraTarget *target) {
    static const float normals[6][4] __asm__("normals.58") = {
        {0.0f, 0.0f, -1.0f, 0.0f}, {-1.0f, 0.0f, 0.0f, 0.0f},
        {0.0f, 0.0f, 1.0f, 0.0f}, {1.0f, 0.0f, 0.0f, 0.0f},
        {0.0f, 1.0f, 0.0f, 0.0f}, {0.0f, -1.0f, 0.0f, 0.0f}
    };
    OnBoardCamera *camera = static_cast<OnBoardCamera *>(view);
    CameraSequence *other = reinterpret_cast<CameraSequence *>(target);
    if (camera->index) return 0;
    if (!camera->sequence) return 0;
    if (!other) return 0;
    if (other == camera->sequence) return 0;

    MapCar *car = other->car;
    float eye[3];
    eye[0] = camera->transformX();
    eye[1] = camera->transformY();
    eye[2] = camera->transformZ();
    float dx = car->positionX(0.0f) - eye[0];
    float dy = car->positionY(0.0f) - eye[1];
    float dz = car->positionZ(0.0f) - eye[2];
    if (dx * dx + dy * dy + dz * dz > 25.0f) return 0;

    int enabled = disableInterrupts();
    pglPushMatrix();
    const SceneCar *body = sceneCar(car, other->index);
    const CarPose *pose = &body->pose;
    float front = body->front + 0.04f;
    float rear = body->rear + 0.04f;
    float halfWidth = body->halfWidth + 0.05f;
    pglLoadIdentity();
    translateModel(pose->x, pose->height, -pose->y);
    gt2k_menu::setCameraParamFloat(poseDegrees(pose->yaw));
    ViewVolume volume;
    float corners[6][4] = {
        {halfWidth, 1.0f, -front, 1.0f}, {-halfWidth, 1.0f, -front, 1.0f},
        {-halfWidth, 1.0f, rear, 1.0f}, {halfWidth, 1.0f, rear, 1.0f},
        {0.0f, 1.0f, 0.0f, 1.0f}, {0.0f, 0.0f, 0.0f, 1.0f}
    };
    float points[6][4];
    int j;
    for (j = 0; j < 6; ++j) projectParticle(points[j], corners[j]);
    for (j = 0; j < 6; ++j) {
        projectParticle(&volume.planes[j].x, normals[j]);
        volume.planes[j].offset = -reinterpret_cast<CameraDirection *>(&volume.planes[j])->dot(
            *reinterpret_cast<CameraDirection *>(points[j]));
    }
    int inside = volume.contains(eye) != 0;
    pglPopMatrix();
    if (enabled) EI();
    return inside;
}

int OnBoardView::updateMode(void *target) {
    return updateView(target) ? 2 : 0;
}

void selectOnBoardCameraView(unsigned int camera, unsigned int index) {
    ((OnBoardCameraState *)camera)->index = index;
    findNextTrackShot(reinterpret_cast<TrackShotCamera *>(camera), 0, 0);
}

unsigned long onBoardCameraIsShotBlocked(void) {
    return 0;
}

void findNextTrackShot(TrackShotCamera *camera, int step, int mask) {
    int first = step != 0;
    int start = camera->index;
    camera->index = 0;
    camera->mirrored = 0;
    TrackShotList *list = camera->course->set->list;
    int count = list->count;
    if (count <= 0) return;
    int index = start + step;
    for (int i = first; i < count; index += step, ++i) {
        if (index < 0) index = count - 1;
        if (index >= count) index = 0;
        TrackShot *shot = &list->shots[index];
        if (((shot->flags & mask) || !mask) && !isTrackShotBlocked(index, mask)) {
            camera->index = index;
            camera->mirrored = (shot->flags >> 1) & 1;
            break;
        }
    }
}

// Searches backwards from start for a shot with any of the mask flags and all of the required ones.
void findPreviousTrackShot(TrackShotCamera *camera, int start, int mask, int required) {
    camera->index = 0;
    camera->mirrored = 0;
    TrackShotList *list = camera->course->set->list;
    int count = list->count;
    if (count <= 0) return;
    for (int i = 0, index = start; i < count; ++i, --index) {
        if (index >= count || index < 0) index = count - 1;
        TrackShot *shot = &list->shots[index];
        if ((shot->flags & mask) && (shot->flags & required) == required) {
            if (!isTrackShotBlocked(index, mask)) {
                camera->index = index;
                camera->mirrored = (shot->flags >> 1) & 1;
                return;
            }
        }
    }
}

float onBoardCameraWeight(void) {
    return 0.0f;
}

unsigned long onBoardCameraCanCut(unsigned int camera) {
    return ((const OnBoardCameraState *)camera)->canCut;
}

unsigned long onBoardCameraInTransition(void) {
    return 1;
}

unsigned long onBoardCameraIsVisible(void) {
    return 1;
}

unsigned long cameraStubReturnZeroTwo(void) { return 0; }

unsigned long cameraStubReturnZeroThree(void) { return 0; }

unsigned long onBoardCameraSelectedIndex(unsigned int camera) {
    return ((const OnBoardCameraState *)camera)->index;
}

void setOnBoardCameraFlag(unsigned int camera, unsigned int enabled) {
    ((OnBoardCameraState *)camera)->flag = enabled;
}

unsigned long onBoardCameraFlag(unsigned int camera) {
    return ((const OnBoardCameraState *)camera)->flag;
}

unsigned long onBoardCameraTarget(unsigned int camera) {
    return ((const OnBoardCameraState *)camera)->target;
}

void setOnBoardCameraSpeedScale(unsigned int camera, float fov) {
    ((OnBoardCameraState *)camera)->angle = fov;
}

__asm__(".comm __ti13OnBoardCamera,12,8");

extern "C" {
extern int __ti13OnBoardCamera[3];

void *onBoardCameraTypeInfo(void) __asm__("__tf13OnBoardCamera");

void slot___tf13OnBoardCamera() __asm__("__tf13OnBoardCamera");
void slot_releaseOnBoardCamera() __asm__("releaseOnBoardCamera");
void slot_raceCameraBaseNoop() __asm__("raceCameraBaseNoop");
void slot_applyOnBoardCameraMatrix__FUiUlUI80() __asm__("applyOnBoardCameraMatrix__FUiUlUI80");
void slot_readVariableCameraPosX__FUi() __asm__("readVariableCameraPosX__FUi");
void slot_readVariableCameraPosY__FUi() __asm__("readVariableCameraPosY__FUi");
void slot_readVariableCameraPosZ__FUi() __asm__("readVariableCameraPosZ__FUi");
void slot_cameraBaseStoreProjectionMatrix() __asm__("cameraBaseStoreProjectionMatrix");
void slot_cameraBaseStoreViewMatrix() __asm__("cameraBaseStoreViewMatrix");
void slot_initReplayCamera__FP16ReplayCameraInitP15ReplayCameraArg() __asm__("initReplayCamera__FP16ReplayCameraInitP15ReplayCameraArg");
void slot_evaluateMode__13ShotSelection() __asm__("evaluateMode__13ShotSelection");
void slot_cameraStubReturnZeroOne__Fv() __asm__("cameraStubReturnZeroOne__Fv");
void slot_applyShotFrustum() __asm__("applyShotFrustum");
void slot_updateMotion__13OnBoardCameraP8ShotRaceP12DrivingInputP9ShotState() __asm__("updateMotion__13OnBoardCameraP8ShotRaceP12DrivingInputP9ShotState");
void slot_onBoardCameraSelectedIndex__FUi() __asm__("onBoardCameraSelectedIndex__FUi");
void slot_cameraStubReturnZeroThree__Fv() __asm__("cameraStubReturnZeroThree__Fv");
void slot_updateMode__11OnBoardViewPv() __asm__("updateMode__11OnBoardViewPv");
void slot_cameraStubReturnZeroTwo__Fv() __asm__("cameraStubReturnZeroTwo__Fv");
void slot_onBoardCameraIsVisible__Fv() __asm__("onBoardCameraIsVisible__Fv");
void slot_onBoardCameraInTransition__Fv() __asm__("onBoardCameraInTransition__Fv");
void slot_raceCameraBaseStubZeroA__Fv() __asm__("raceCameraBaseStubZeroA__Fv");
void slot_onBoardCameraCanCut__FUi() __asm__("onBoardCameraCanCut__FUi");
void slot_onBoardCameraWeight__Fv() __asm__("onBoardCameraWeight__Fv");
void slot_raceCameraBaseStubZeroB__Fv() __asm__("raceCameraBaseStubZeroB__Fv");
void slot_updateView__13OnBoardCameraP12CameraTarget() __asm__("updateView__13OnBoardCameraP12CameraTarget");
}

extern const VirtualSlot onBoardCameraDispatch[] = {
    VIRTUAL_SLOT(__tf13OnBoardCamera),
    VIRTUAL_SLOT(releaseOnBoardCamera),
    VIRTUAL_SLOT(raceCameraBaseNoop),
    VIRTUAL_SLOT(applyOnBoardCameraMatrix__FUiUlUI80),
    VIRTUAL_SLOT(readVariableCameraPosX__FUi),
    VIRTUAL_SLOT(readVariableCameraPosY__FUi),
    VIRTUAL_SLOT(readVariableCameraPosZ__FUi),
    VIRTUAL_SLOT(cameraBaseStoreProjectionMatrix),
    VIRTUAL_SLOT(cameraBaseStoreViewMatrix),
    VIRTUAL_SLOT(initReplayCamera__FP16ReplayCameraInitP15ReplayCameraArg),
    VIRTUAL_SLOT(evaluateMode__13ShotSelection),
    VIRTUAL_SLOT(cameraStubReturnZeroOne__Fv),
    VIRTUAL_SLOT(applyShotFrustum),
    VIRTUAL_SLOT(updateMotion__13OnBoardCameraP8ShotRaceP12DrivingInputP9ShotState),
    VIRTUAL_SLOT(onBoardCameraSelectedIndex__FUi),
    VIRTUAL_SLOT(cameraStubReturnZeroThree__Fv),
    VIRTUAL_SLOT(updateMode__11OnBoardViewPv),
    VIRTUAL_SLOT(cameraStubReturnZeroTwo__Fv),
    VIRTUAL_SLOT(onBoardCameraIsVisible__Fv),
    VIRTUAL_SLOT(onBoardCameraInTransition__Fv),
    VIRTUAL_SLOT(raceCameraBaseStubZeroA__Fv),
    VIRTUAL_SLOT(onBoardCameraCanCut__FUi),
    VIRTUAL_SLOT(onBoardCameraWeight__Fv),
    VIRTUAL_SLOT(raceCameraBaseStubZeroB__Fv),
    VIRTUAL_SLOT(updateView__13OnBoardCameraP12CameraTarget),
};

extern "C" void *onBoardCameraTypeInfo(void) {
    if (!__ti13OnBoardCamera[0]) {
        __tf18VariableCameraBase();
        __rtti_si(__ti13OnBoardCamera, "13OnBoardCamera", __ti18VariableCameraBase);
    }
    return __ti13OnBoardCamera;
}
