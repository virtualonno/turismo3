#ifdef __GNUG__
#pragma implementation "car_model_pool_deferred.h"
#endif
#include <string.h>
#include <new>
#include "gt3/compiler.h"
#include "gt3/edition.h"
#include "ps2_hw.h"
#include "core/camera/battle_focus.h"
#include "core/garage/car_model_state.h"
#include "core/graphics/car_light.h"
#include "core/graphics/ee_math.h"
#include "core/graphics/model_layout.h"
#include "core/graphics/pgl.h"
#include "core/graphics/pgl_matrix.h"
#include "core/graphics/pgl_project.h"
#include "core/graphics/pgl_vu.h"
#include "core/graphics/tire_dimensions.h"
#include "core/graphics/tire_packet.h"
#include "core/graphics/wheel_layout.h"
#include "core/race/body_physics_settings.h"
#include "core/race/map_car.h"
#include "core/race/race_course.h"
#include "core/race/race_entry.h"
#include "core/race/show_room_car.h"
#include "core/system/heap_operations.h"
#include "core/system/pdistd_heap.h"
#include "core/system/unit_arena.h"

extern unsigned char raceHeapStorage[];

UnitArena<64> raceModelArena;

enum { ModelBlockSize = 0xa8000, PoolBytes = 7 * ModelBlockSize + 128 };

extern const int wheelPass[] = { 0, 16, -1 };

struct WheelSamples;
struct ParticleRenderer;
typedef void (*ModelLoadCallback)(EntryActivity *, void *);

extern void clearCarModelState(unsigned int state);
extern void setCarModelScale(unsigned int state, float scale);
extern void setCarModelFloat48(unsigned int state, float fade);
extern void setCarModelResource(CarModelState *state, ModelResource *model, int relocate);
extern void submitCarFlare(void *frame, CarLightEntry *light, float strength, int directional);
extern char *wheelPath(char *dst, const char *name, int menu);
extern char *tirePath(char *dst, int number, int menu);
extern int selectModelTire(ModelLayout *layout, int setting, int mode);
extern void drawCarShadow(CarModelState *state);
extern float wheelOffsetSample(const WheelSamples *car, int wheel, float t);
extern float squaredWheelRotation(const WheelSamples *car, int wheel, float t);
extern float wheelLongitudinal(const MapCar *, int, float) __asm__("carWheelLongitudinalOffset__FUiUi");
extern void drawSimpleTire(const TireDimensions *tire, float toe, float camber, float rotation);
extern void emitSparks(ParticleRenderer *renderer, float *position, float *direction, float *plane, int count);

namespace pdistd {
float expf(float);
}

namespace gt2k_menu {
void prepareCarPreviewB(void *data);
}

extern "C" {
void applyModelFade(CarModelState *state);
void resetModelFade(CarModelState *state);
float raceModeValue(MapCar *car);
void drawFlareStrip(void *ctx_p, void *obj_p, float intensity);
void queueModelRead(const char *path, void *buffer, int offset,
                    ModelLoadCallback callback, EntryActivity *entry, int flags);
void pgluReflect(float x, float y, float z, float normalX, float normalY, float normalZ);
void *identityCarModelPtr(void *root);
void *getRoot__Q29gt2k_menu10RenderBase(void *menu);
}

struct CarSlotHead {
    unsigned char pad00[0x90];
    virtual ~CarSlotHead();
};

struct RaceTireModel : CarSlotHead {
    RaceTireModel();
    virtual ~RaceTireModel();
    unsigned char pad94[0x18c - 0x94];
};

struct IndexedInnerRecord {
    unsigned char base[4];
    int value;
};

struct IndexedRecordHandle {
    IndexedInnerRecord *inner;
};

struct MenuPlayer {
    int id;
    int flags;
    int slot;
};

struct DepthOfFieldOwnerView {
    unsigned char pad_0[1708];
    unsigned int field_6ac;
    unsigned int field_6b0;
};

#include "car_model_pool_deferred.h"

struct TireModelState : TireOwner {
    int defaultVariant;
    unsigned char render[0x18c - sizeof(TireOwner) - 4];

    void setWheel(int index) { wheel = index; }
    void setDefaultVariant(int variant) { defaultVariant = variant; }
    void setLayout(WheelLayout *wheels) { layout = wheels; }
    void setShape(TireShape *profile) { shape = profile; }
    void configure(int tire, int variant, float w, float r, float degrees);
    TStripChunk *build(TStripChunk *buffer);
};

extern void drawWheel(TireModelState *, float, float, float, int, float, int, float)
    __asm__("drawWheel__14TireModelStatefffifif");
extern "C" void drawShowRoomWheel(TireDimensions *, float toe, float camber,
                                  int, float rotation, float, int, float)
    __asm__("drawWheel__14TireModelStatefffifif");

struct WheelMotionSettings {
    char settings[3744];
    float sampleScale, distanceFactor;
};

struct WheelView {
    char view[128];
    WheelMotionSettings *motion;
};

struct ShowRoomWheels {
    char model[60];
    struct Wheel {
        TireDimensions tire;
        char data[396 - sizeof(TireDimensions)];
    } wheels[4];
};

// The current model-view matrix keeps its up vector in vf29.
static inline void readModelUp(float (&up)[3]) {
    long xy, z;
    vu0_vnop();
    VU0_QMFC2_NI(xy, 29);
    EE_PCPYUD(z, xy, xy);
    EE_SDL_SDR_MEM(up, xy);
    EE_SWL_SWR_MEM_HI(up, z);
}

#define STORE_WHEEL_VECTOR(screen) do { \
    long low, high; \
    VU0_QMFC2_NI(low, 16); \
    EE_PCPYUD(high, low, low); \
    EE_SDL_SDR_MEM(*(screen), low); \
    EE_SDL_SDR_MEM_HI(*(screen), high); \
} while (0)

// Project the wheel centre without converting to GS fixed-point coordinates.
static inline void projectWheel(float *out, const float *position) {
    vu0_vnop();
    pgluLoadClipMatrix();
    const UnalignedVector *point = reinterpret_cast<const UnalignedVector *>(position);
    long xy, zw;
    EE_LDL_LDR_MEM(xy, *point);
    EE_LDL_LDR_MEM_HI(zw, *point);
    EE_PCPYLD_INPLACE(zw, xy);
    VU0_QMTC2_NI(zw, 16);
    TO_CLIP_SPACE();
    DIVIDE_BY_W();
    UnalignedVector *screen = reinterpret_cast<UnalignedVector *>(out);
    STORE_WHEEL_VECTOR(screen);
}

// The current model-view matrix keeps its translation in vf31.
#define READ_MODEL_POSITION(position) do { \
        long xy, z; \
        VU0_QMFC2_NI(xy, 31); \
        EE_PCPYUD(z, xy, xy); \
        EE_SDL_SDR_MEM(position, xy); \
        EE_SWL_SWR_MEM_HI(position, z); \
    } while (0)

void resetEntryActivity(void *ptr);

void modelBlockLoaded(EntryActivity *entry, ModelBlockOwner *block) {
    entry->setModelBlock(block);
}

void wheelAssetLoaded(EntryActivity *entry, WheelAsset *asset) {
    entry->setWheelAsset(asset);
}

void wheelLayoutLoaded(EntryActivity *entry, WheelLayout *layout) {
    entry->setWheelLayout(layout);
}

void createModelPool() {
    void *buffer = pdistd::malloc(PoolBytes);
    raceModelArena.reset(buffer, PoolBytes, ModelBlockSize);
}

void destroyModelPool() {
    pdistd::free(raceModelArena.clear());
}

void *RaceCarModel::operator new(unsigned int size) {
    return pdistdAllocatorAllocate(raceHeapStorage, size, 16);
}

void RaceCarModel::operator delete(void *ptr, unsigned int) {
    pdistdAllocatorFree(raceHeapStorage, ptr);
}

RaceCarModel::RaceCarModel() {
    buffer = 0;
    f_6b0 = 0;
    f_6b4 = 0;
    f_6b8 = 0;
    for (int i = 0; i < 4; ++i)
        for (int j = 3; j >= 0; --j)
            f_66c[i][j] = 0;
}

RaceCarModel::~RaceCarModel() {
    resetEntryActivity(this);
}

// The copy owns a fresh model block, so its tires are rebuilt against it.
EntryActivity &EntryActivity::operator=(const EntryActivity &other) {
    resetEntryActivity(this);
    wheelLoaded = other.wheelLoaded;
    setCar(other.recordCar, other.colorIndex);
    defaultLoaded = other.defaultLoaded;

    ModelBlockOwner *block = (ModelBlockOwner *)raceModelArena.alloc();
    buffer = block;
    memcpy(block, other.buffer, ModelBlockSize);
    setModelBlock(block);
    resetActivity();
    return *this;
}

void resetEntryActivity(void *ptr) {
    RaceCarModel *self = (RaceCarModel *)ptr;
    if (self->buffer != 0) {
        clearCarModelState((unsigned int)&self->modelState);
        raceModelArena.free(self->buffer);
    }
    self->buffer = 0;
    self->f_6b4 = 0;
    self->f_6b8 = 0;
}

void EntryActivity::configure(const char *profile) {
    if (!buffer) {
        char *path = static_cast<char *>(raceModelArena.alloc());
        strcpy(path, profile);
        queueModelRead(path, path, 0, (ModelLoadCallback)modelBlockLoaded, this, 0);
    }
}

void EntryActivity::setModelBlock(ModelBlockOwner *block) {
    buffer = block;
    if (block) {
        block->fixup();
        setCarModelResource(&modelState, static_cast<ModelBlockOwner *>(buffer)->model, 0);
    } else {
        raceModelArena.free(buffer);
    }
}

void EntryActivity::applySettings(const int *settings, int mode) {
    if (wheelLoaded) return;
    for (int i = 0; i < 1; ++i) {
        ModelBlockOwner *block = static_cast<ModelBlockOwner *>(buffer);
        ModelLayout *layout = block->layout;
        char *path = reinterpret_cast<char *>(block->texture);
        int tire = selectModelTire(layout, settings[i], mode);
        if (tire == layout->defaultTire) return;
        tirePath(path, tire, 0);
        queueModelRead(path, path, 0, (ModelLoadCallback)wheelAssetLoaded, this, 0);
    }
}

void EntryActivity::setWheelAsset(WheelAsset *asset) {
    if (asset != 0) {
        asset->fixup();
        wheelLoaded = ActivityPartLoaded;
    }
}

void EntryActivity::applyDefault(int value) {
    if (!defaultLoaded) {
        char *path = reinterpret_cast<char *>(static_cast<ModelBlockOwner *>(buffer)->wheel);
        wheelPath(path, reinterpret_cast<const char *>(value), 0);
        queueModelRead(path, path, 0, (ModelLoadCallback)wheelLayoutLoaded, this, 0);
    }
}

void EntryActivity::setWheelLayout(WheelLayout *layout) {
    if (layout) {
        layout->fixup();
        defaultLoaded = ActivityPartLoaded;
    }
}

// The strips of all four tires are packed into the block behind the car model.
void EntryActivity::resetActivity() {
    TStripChunk *strip = (TStripChunk *)((ModelBlockOwner *)buffer)->alignedEnd();
    TransmissionParams *sizes = &((MapCar *)recordCar)->params.transmission;
    int color = colorIndex;
    ModelLayout *model = ((ModelBlockOwner *)buffer)->layout;

    for (int i = 0; i < 4; ++i) {
        ((TireModelState *)slots)[i].setWheel(i);
        ((TireModelState *)slots)[i].setDefaultVariant(color);
        const ModelLayout::Axle *axle = &model->axles[i / 2];
        float width = axle->faceRadius;
        float radius = axle->faceOffset;
        float angle = axle->variantAngle;
        int rim = axle->tire;
        int variant = axle->variant;
        ((TireModelState *)slots)[i].setLayout(((ModelBlockOwner *)buffer)->wheel);
        ((TireModelState *)slots)[i].setShape((TireShape *)((ModelBlockOwner *)buffer)->texture);

        TireModelState *tire = &((TireModelState *)slots)[i];
        tire->configure(rim, variant, width, radius, angle);
        tire->setProfile(sizes->tireWidth[i >> 1], sizes->tireRadius[i >> 1], sizes->tireSidewall[i >> 1]);
        strip = tire->build(strip);
    }
}

void EntryActivity::applyCarTransform(float delta) {
    MapCar *car = (MapCar *)recordCar;
    const float radToDeg = 57.29578f;
    float x = car->positionX(delta);
    float y = car->positionY(delta);
    float z = car->positionZ(delta);
    translateModel(x, y, z);
    gt2k_menu::setCameraParamFloat(car->heading(delta) * radToDeg);
    pglRotateX(car->pitch(delta) * radToDeg);
    pglRotateZ(-(car->roll(delta) * radToDeg));
}

void EntryActivity::advanceActivity(float delta) {
    MapCar *car = (MapCar *)recordCar;
    const float radToDeg = 57.29578f;
    float x = car->angleX(delta);
    float y = car->angleY(delta);
    float z = car->angleZ(delta);
    float normal[3];
    pglPushMatrix();
    pglLoadIdentity();
    gt2k_menu::setCameraParamFloat(car->headingAngle(delta) * radToDeg);
    pglRotateX(car->groundPitch(delta) * radToDeg);
    pglRotateZ(-(car->groundRoll(delta) * radToDeg));
    readModelUp(normal);
    pglPopMatrix();
    pgluReflect(x, y, z, normal[0], normal[1], normal[2]);
}

extern "C" void notifyEntryActivityNoop(void) {
}

void EntryActivity::applyGroundTransform(float delta) {
    MapCar *car = (MapCar *)recordCar;
    const float radToDeg = 57.29578f;
    float x = car->angleX(delta);
    float y = car->angleY(delta);
    float z = car->angleZ(delta);
    translateModel(x, y, z);
    gt2k_menu::setCameraParamFloat(car->headingAngle(delta) * radToDeg);
    pglRotateX(car->groundPitch(delta) * radToDeg);
    pglRotateZ(-(car->groundRoll(delta) * radToDeg));
}

void EntryActivity::sampleChannel(int, float delta) {
    pglPushMatrix();
    applyGroundTransform(delta);
    drawCarShadow(&modelState);
    pglPopMatrix();
}

void EntryActivity::sampleTrigger(float delta) {
    pglPushMatrix();
    applyGroundTransform(delta);
    modelState.drawPass();
    pglPopMatrix();
}

void EntryActivity::sampleState(float delta) {
    pglPushMatrix();
    applyGroundTransform(delta);
    gt2k_menu::prepareCarPreviewB(&modelState);
    pglPopMatrix();
}

void EntryActivity::enableSample(float delta, int enabled) {
    CarModelState *state = &modelState;
    state->variant = colorIndex;
    pglPushMatrix();
    applyModelFade(state);
    if (enabled) {
        applyCarTransform(delta);
    }
    state->draw();
    resetModelFade(state);
    pglPopMatrix();
}

void EntryActivity::sampleMode(int mode, float speedScale, float delta, int level) {
    MapCar *car = reinterpret_cast<MapCar *>(recordCar);
    const WheelSamples *samples = reinterpret_cast<const WheelSamples *>(car);
    const WheelMotionSettings *motion = (*reinterpret_cast<WheelView **>(car->course))->motion;
    int pass = wheelPass[mode];
    const float radToDeg = 57.29578f;
    float blend = 0.0f;
    pglPushMatrix();
    applyModelFade(&modelState);
    applyCarTransform(delta);
    for (int i = 0; i < 4; ++i) {
        float position[4], movement[4], projected[4];
        position[0] = car->wheelOffset(i, delta);
        position[1] = car->wheelHeight(i, delta);
        position[2] = wheelLongitudinal(car, i, delta);
        position[3] = 1.0f;
        float rotation = wheelOffsetSample(samples, i, delta);
        if (mode) {
            projectWheel(projected, position);
            movement[0] = projected[0] - slotTable[i][0];
            movement[1] = projected[1] - slotTable[i][1];
            movement[2] = projected[2] - slotTable[i][2];
            slotTable[i][0] = projected[0];
            slotTable[i][1] = projected[1];
            slotTable[i][2] = projected[2];
            float scale = motion->sampleScale;
            float distance = EeMath::sqrt(movement[0] * movement[0] + movement[1] * movement[1]);
            float t = scale * pdistd::expf(motion->distanceFactor * distance);
            blend = wheelOffsetSample(samples, i, t) - rotation;
        }
        pglPushMatrix();
        float roll = rotation * radToDeg;
        translateModel(position[0], position[1], position[2]);
        TireModelState *tire = reinterpret_cast<TireModelState *>(&slots[i * 0x18c]);
        float steer = car->wheelSteer(i, delta) * radToDeg;
        float camber = car->wheelCamber(i, delta) * radToDeg;
        float speed = squaredWheelRotation(samples, i, delta) * speedScale;
        drawWheel(tire, steer, camber, roll, level, speed, pass, blend);
        pglPopMatrix();
    }
    resetModelFade(&modelState);
    pglPopMatrix();
}

void EntryActivity::sampleValue(float, float delta) {
    MapCar *car = (MapCar *)recordCar;
    const float radToDeg = 57.29578f;
    pglPushMatrix();
    applyModelFade(&modelState);
    applyCarTransform(delta);
    for (int i = 0; i < 4; ++i) {
        pglPushMatrix();
        float x = car->wheelOffset(i, delta);
        float y = car->wheelHeight(i, delta);
        float z = wheelLongitudinal(car, i, delta);
        translateModel(x, y, z);
        float toe = car->wheelSteer(i, delta) * radToDeg;
        float camber = car->wheelCamber(i, delta) * radToDeg;
        float rotation = wheelOffsetSample((WheelSamples *)car, i, delta) * radToDeg;
        drawSimpleTire((TireDimensions *)(slots + i * 396), toe, camber, rotation);
        pglPopMatrix();
    }
    resetModelFade(&modelState);
    pglPopMatrix();
}

void drawShowRoomWheels(ShowRoomWheels *model, ShowRoomCar *car) {
    pglPushMatrix();
    for (int i = 0; i < 4; ++i) {
        pglPushMatrix();
        float x = car->wheelX(i, 0.0f, 0.0f);
        float y = car->rideHeight(i, 0.0f, 0.0f);
        float z = car->wheelZ(i, 0.0f, 0.0f);
        translateModel(x, y, z);
        float toe = car->wheelToe(i, 0.0f, 0.0f) * 57.29578f;
        float camber = car->wheelCamber(i, 0.0f, 0.0f) * 57.29578f;
        pglDepthMask(0);
        setHudWriteMask(0xff000000);
        drawSimpleTire(&model->wheels[i].tire, toe, camber, 0.0f);
        pglDepthMask(1);
        setHudWriteMask(~0u);
        drawShowRoomWheel(&model->wheels[i].tire, toe, camber, 0, 0.0f, 0.0f, 0, 0.0f);
        pglPopMatrix();
    }
    pglPopMatrix();
}

extern "C" void notifyActiveEntryNoop(void) {
}

// The existing no-argument entry point also consumes the frame fraction in f12.
void drawActivityModel(EntryActivity *entry, float delta) __asm__("updateActivity__13EntryActivity");
void drawActivityModel(EntryActivity *entry, float delta) {
    CarModelState *state = &entry->modelState;
    pglPushMatrix();
    entry->applyCarTransform(delta);
    state->drawModel();
    pglPopMatrix();
}

// Throws sparks where the body's low points scrape along a hard road.
void EntryActivity::beginFrame(void *frame, float delta) {
    MapCar *car = (MapCar *)recordCar;
    ModelLayout *points = ((ModelBlockOwner *)buffer)->layout;
    RaceCourse *course = car->course;
    if (mapCarStatus(car) < 2) return;
    if (!points->sparkCount) return;
    const BodyPhysicsSettings *settings = &bodyPhysicsSettings;
    const float *velocity = car->state.velocity;
    float position[3], plane[4], direction[3];
    direction[0] = velocity[0];
    direction[1] = velocity[2];
    direction[2] = -velocity[1];
    float limit = settings->speedLimit;
    if (direction[0] * direction[0] + direction[1] * direction[1] + direction[2] * direction[2]
        < limit * limit * 0.07716049f) return;
    pglPushMatrix();
    pglLoadIdentity();
    float x = car->positionX(delta);
    float y = car->positionY(delta);
    float z = car->positionZ(delta);
    translateModel(x, y, z);
    VU_WAIT();
    READ_MODEL_POSITION(position);
    const float radToDeg = 57.29578f;
    gt2k_menu::setCameraParamFloat(car->heading(delta) * radToDeg);
    pglRotateX(car->pitch(delta) * radToDeg);
    pglRotateZ(-(car->roll(delta) * radToDeg));
    int hint = car->state.courseHint;
    int surface = 0;
    course->normal(position, &hint, &surface, plane);
    if (hint < 0) {
        pglPopMatrix();
        return;
    }
    switch (surface) {
    case 0:
    case 1:
    case 7:
    case 9:
        break;
    default:
        pglPopMatrix();
        return;
    }
    for (int i = 0; i < points->sparkCount; ++i) {
        pglPushMatrix();
        const float *point = points->sparkPoints[i];
        translateModel(point[0], point[1], point[2]);
        READ_MODEL_POSITION(position);
        float height = -(plane[0] * position[0] + plane[2] * position[2] + plane[3]) / plane[1];
        if (position[1] < height || settings->flags) {
            int count = (int)((height - position[1]) * settings->distanceLimit);
            position[1] = height + 0.05f;
            if (count < settings->minCount) count = settings->minCount;
            if (count > settings->maxCount) count = settings->maxCount;
            emitSparks((ParticleRenderer *)frame, position, direction, plane, count);
        }
        pglPopMatrix();
    }
    pglPopMatrix();
}

void EntryActivity::setActivitySource(void *) {
    MapCar *car = (MapCar *)recordCar;
    CarModelState *state = &modelState;
    state->setFlag(car->state.f_42c > 0.0f ? 1 : 0);
    for (int i = 0; i < 4; ++i) {
        state->setWeight(i, car->wheelWearScale(i, 0.0f));
    }
    setCarModelFloat48((unsigned int)state, raceModeValue(car));
    setCarModelScale((unsigned int)state, car->sampleValue(0.0f));
}

void EntryActivity::processFrame(void *frame, float delta) {
    MapCar *car = (MapCar *)recordCar;
    int brakeFlag = (car->state.f_42c > 0.0f) ? 1 : 0;
    bool active = brakeFlag != 0;
    ModelLayout *lights = ((ModelBlockOwner *)buffer)->layout;
    if (mapCarStatus(car) < 2) return;
    pglPushMatrix();
    applyCarTransform(delta);
    for (int i = 0; i < lights->headCount; ++i)
        submitCarFlare(frame, &lights->headLights[i], 1.0f, 1);
    float fraction = modelState.history.fraction();
    if (fraction > 0.0f) {
        for (int i = 0; i < lights->brakeCount; ++i) {
            CarLightEntry *light = &lights->brakeLights[i];
            if (light->flags & 1)
                submitCarFlare(frame, light, fraction, 1);
            else if (active)
                submitCarFlare(frame, light, 1.0f, 1);
        }
    }
    for (int i = 0; i < lights->tailCount; ++i)
        submitCarFlare(frame, &lights->tailLights[i], 1.0f, 0);
    pglPopMatrix();
}

void EntryActivity::finishFrame(void *frame, float delta) {
    MapCar *car = (MapCar *)recordCar;
    int brakeFlag = (car->state.f_42c > 0.0f) ? 1 : 0;
    bool active = brakeFlag != 0;
    ModelLayout *lights = ((ModelBlockOwner *)buffer)->layout;
    pglPushMatrix();
    applyCarTransform(delta);
    for (int i = 0; i < lights->headCount; ++i) {
        drawFlareStrip(frame, &lights->headLights[i], 1.0f);
    }
    float fraction = modelState.history.fraction();
    if (fraction > 0.0f) {
        for (int i = 0; i < lights->brakeCount; ++i) {
            CarLightEntry *light = &lights->brakeLights[i];
            if (light->flags & 1) {
                drawFlareStrip(frame, light, fraction);
            } else if (active) {
                drawFlareStrip(frame, light, 1.0f);
            }
        }
    }
    for (int i = 0; i < lights->tailCount; ++i) {
        drawFlareStrip(frame, &lights->tailLights[i], 0.3f);
    }
    pglPopMatrix();
}

template<unsigned int Alignment>
void UnitArena<Alignment>::initPool() {
    unsigned int block = ((int)m_buffer + (int)(Alignment - 1)) & ~(int)(Alignment - 1);
    unsigned int stride = (m_capacity + (int)(Alignment - 1)) & ~(int)(Alignment - 1);
    unsigned int end = (int)m_buffer + m_unitSize;
    unsigned int head = 0;
    m_usedCount = 0;
    m_freeCount = 0;
    for (unsigned int next = block + stride; next <= end; next += stride) {
        *(void **)block = (void *)head;
        head = block;
        block = next;
        ++m_freeCount;
    }
    m_freeHead = (void *)head;
}
