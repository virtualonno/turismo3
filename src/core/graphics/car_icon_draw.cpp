#include <eekernel.h>
#include "core/camera/zoom_projection.h"
#include "core/garage/equipment_records.h"
#include "core/graphics/ee_math.h"
#include "core/graphics/pgl.h"
#include "core/graphics/pgl_buffer.h"
#include "core/graphics/pgl_matrix.h"
#include "core/graphics/surface.h"
#include "core/menu/page_manager.h"
#include "core/race/race_entry.h"
#include "core/race/show_room_car.h"
#include "core/system/virtual_slot.h"
#include "game/CarIconMaker.h"
#include "gt3/edition.h"
#include "core/race/race_modes.h"
#include "core/race/race_organization.h"
#include <new>
#include "core/system/unit_arena_64.h"
#include "core/system/rtti_runtime.h"

struct ShowRoomWheels;
void drawShowRoomWheels(ShowRoomWheels *model, ShowRoomCar *car);
void setSceneFogRange(float start, float end);
extern void setGameObject(GameObject *object);

namespace ModelSet {
void setSecondBinding(unsigned int binding);
}

extern "C" {
void *getRoot__Q29gt2k_menu10RenderBase(void *);
CarModelState *identityCarModelPtr(void *);
void pglClearColor4f(float red, float green, float blue, float alpha);
void setModelAlphaMode(int func, float);
void setModelBlendFactors(int func, int reference);
void sinCosPair(float, float *, float *);
void pglTexRectf(float x0, float y0, float x1, float y1, float srcU0, float srcV0, float srcU1, float srcV1);
void pglLightParameter(int light, int property, const float *value);
float arcTangent(float x);
void destroyGameObject(GameObject *object, int flags) __asm__("_$_10GameObject");
}

struct IconEntry {
    unsigned char links[24];
    CarPhysics *car;
    int reserved;
    unsigned char equipment[0x11f8 - 0x20];
    EntryActivity activity;
};

static float s_carIconLightDirection[4] = { 1.0f, 0.5f, -10.5f, 0.0f };
static float s_carIconLightAmbient[4] = { 0.8f, 0.8f, 0.8f, 1.0f };
static float s_carIconLightDiffuse[4] = { 1.5f, 1.5f, 1.5f, 1.0f };
static float s_carIconLightSpecular[4] = { 1.0f, 1.0f, 1.0f, 1.0f };

// Binds a surface as the source of a filtered reduction.
static inline void bindFiltered(const Surface &source) {
    source.bindTexture();
    pglTexParameter(3, 1);
    pglTexParameter(2, 1);
}

CarIconBuffer::CarIconBuffer() {
    *reinterpret_cast<void **>(data + 0x2040) =
        reinterpret_cast<void *>((reinterpret_cast<unsigned int>(data) + 63u) & ~63u);
}

CarIconMaker::CarIconMaker(int count, CarIconBuffer *output, RaceOrganization *org)
    : maxCount(count), buffers(output), race(org), phase(0) {}

void CarIconMaker::run() {
    int caller = GetThreadId();
    phase = 0;
    threadId = caller;
    CancelWakeupThread(GetThreadId());
    setGameObject(this);
    SleepThread();
    setPageMode(1);
}

void CarIconMaker::finish() {
    setGameObject(0);
    WakeupThread(threadId);
}

void CarIconMaker::update() {
    if (phase != 0 && phase++ >= 2)
        finish();
}

extern "C" void renderCarIconList(DrawList *list);
extern "C" void renderCarIconList(DrawList *list) {
    int i;

    if (list->frame == 0) {
        for (i = 0; i < list->source->grid->count && i < list->count; i++) {
            Surface surface(0, 64, 32);
            drawCarIcon(list, i, &surface);
            surface.readPixels(*reinterpret_cast<void **>(list->entries[i].data + 0x2040), 0);
        }
        list->frame++;
    }
}

#if !GT3_PRIZE_MATRIX_BLEND
float carIconAsin(float x) {
    return arcTangent(x / EeMath::sqrt(1.0f - x * x));
}

float carIconAcos(float x) {
    return 1.5707964f - carIconAsin(x);
}
#endif

// Renders one garage car at twice the icon's size and reduces it into the output, colour and
// silhouette alpha apart.
void drawCarIcon(DrawList *list, int index, Surface *output) {
    IconEntry *entry = list->source->grid->entries[index];
    ShowRoomCar car;
    EngineCondition condition;
    CarEquipments *equipment = reinterpret_cast<CarEquipments *>(entry->equipment);
    car.setup(equipment, &condition);
    EntryActivity *activity = &entry->activity;
    CarPhysics *physics = entry->car;
    float length = CAR_LENGTH_MM(equipment) * 0.001f;
    float bodyHeight = CAR_HEIGHT_MM(equipment) * 0.001f;
#if !GT3_PRIZE_MATRIX_BLEND
    // The Japanese release also looks the width up, though nothing uses it.
    float bodyWidth = CAR_WIDTH_MM(equipment) * 0.001f;
#endif
    float tireRadius = physics->params.transmission.tireRadius[0];
    float lift = tireRadius - car.rideHeight(0, 0.0f, 0.0f);

    Surface reflection(0, 128, 128);
    reflection.bindDraw();
    pglClearColor4f(0.0f, 0.0f, 0.0f, 1.0f);
    setHudDrawMode(1);
    PglTexture textures[2];
    reflection.getTexture(textures);
    ModelSet::setSecondBinding(reinterpret_cast<unsigned>(textures));

    int width = 64, height = 32;
    Surface image(0, width * 2, height * 2);
    image.bindDraw();
    Surface depth(image, 49);
    depth.bindDepth();
    pglClearColor4f(0.0f, 0.0f, 0.0f, 0.0f);
    setHudDrawMode(3);
    int w = image.width;
    int h = image.getDisplayHeight();
    pglScissor(0, 0, w, h);
    pglMatrixMode(1);
    pglLoadIdentity();
    float distance = h / raceTangent(0.157f);
    setCameraFrustum(-w * 0.5f, w * 0.5f, -h * 0.5f, h * 0.5f, 0.01f,
                     distance + w * 0.5f, distance);
    pglMatrixMode(0);
    pglLoadIdentity();
    translateModel(0.0f, 0.0f, -distance);
    scaleModel(35.0f, 35.0f, 35.0f);
    translateModel(0.0f, lift - bodyHeight * 0.5f, 0.0f);
    gt2k_menu::setCameraParamFloat(158.0f);
    list->setupLighting();
    pglEnable(5);
    setSceneFogRange(0.0f, 1.0f);
    identityCarModelPtr(getRoot__Q29gt2k_menu10RenderBase(activity))->forcedLevel = 0;
    activity->enableSample(0.0f, 0);
    drawShowRoomWheels(reinterpret_cast<ShowRoomWheels *>(activity), &car);
    pglDisable(4);
    pglDisable(6);
    pglDisable(5);
    pglDisable(8);
    pglDisable(3);

    // Extract the silhouette before reducing the colour and alpha planes separately.
    pglColor4f(1.0f, 1.0f, 1.0f, 1.0f);
    image.bindTexture();
    pglEnable(3);
    setModelAlphaMode(5, 0.5f);
    setHudWriteMask(0xff000000);
    pglFillRect(0, 0, width * 2, height * 2);
    pglDisable(3);
    Surface mask(image, 0);
    mask.bindDraw();
    image.bindTexture();
    pglClearColor4f(0.0f, 0.0f, 0.0f, 0.0f);
    setHudDrawMode(1);
    pglTexParameter(3, 0);
    pglTexParameter(2, 0);
    pglEnable(4);
    setModelBlendFactors(6, 64);
    for (int radius = 0; radius <= 0; ++radius) {
        for (float angle = 0.0f; angle < 6.28f; angle += 6.28f / 16) {
            if (radius == 0 && angle != 0.0f) continue;
            float x, y;
            sinCosPair(angle, &x, &y);
            x *= radius;
            y *= radius;
            pglTexRectf(x, y, width * 2 + x, height * 2 + y, 0.0f, 0.0f, width * 2, height * 2);
        }
    }
    pglDisable(4);
    setHudWriteMask(~0u);
    image.bindDraw();
    bindFiltered(image);
    pglTexRectf(0.0f, 0.0f, width * 2, height * 2, 0.5f, 0.5f, width * 2 + 0.5f, height * 2 + 0.5f);
    output->bindDraw();
    bindFiltered(mask);
    setHudWriteMask(0xff000000);
    pglTexRectf(0.0f, 0.0f, width, height, 0.5f, 0.5f, width * 2 + 0.5f, height * 2 + 0.5f);
    bindFiltered(image);
    setHudWriteMask(0x00ffffff);
    pglTexRectf(0.0f, 0.0f, width, height, 0.5f, 0.5f, width * 2 + 0.5f, height * 2 + 0.5f);
    setHudWriteMask(~0u);
}

void DrawList::setupLighting() {
    pglLightParameter(102, 0, s_carIconLightAmbient);
    pglLightParameter(102, 1, s_carIconLightDiffuse);
    pglLightParameter(102, 4, s_carIconLightSpecular);
    pglLightParameter(102, 13, s_carIconLightDirection);
    pglDisable(101);
    pglEnable(102);
    pglDisable(103);
    pglDisable(104);
}

void updateRecordOverlay(void *overlay, void *org) {
    RaceOrganization *race = static_cast<RaceOrganization *>(org);
    CarIconMaker maker(race->entryCount(), static_cast<CarIconBuffer *>(overlay), race);
    maker.run();
}

__asm__(".comm __ti12CarIconMaker,12,8");

extern "C" {
void *gameObjectTypeFn(void) __asm__("__tf10GameObject");
extern int __ti10GameObject[2];
extern int __ti12CarIconMaker[3];
void slot___tf12CarIconMaker() __asm__("__tf12CarIconMaker");
void slot__$_12CarIconMaker() __asm__("_$_12CarIconMaker");
void slot_update__12CarIconMaker() __asm__("update__12CarIconMaker");
void slot_renderCarIconList() __asm__("renderCarIconList");
void slot_v04__10GameObject() __asm__("v04__10GameObject");
}

extern const VirtualSlot carIconMakerDispatch[] __asm__("_vt$12CarIconMaker");
const VirtualSlot carIconMakerDispatch[] __attribute__((aligned(8))) = {
    VIRTUAL_SLOT(__tf12CarIconMaker),
    VIRTUAL_SLOT(_$_12CarIconMaker),
    VIRTUAL_SLOT(update__12CarIconMaker),
    VIRTUAL_SLOT(renderCarIconList),
    VIRTUAL_SLOT(v04__10GameObject),
};

extern "C" {
void *carIconMakerTypeFn(void) __asm__("__tf12CarIconMaker");
void *carIconMakerTypeFn(void) {
    if (!__ti12CarIconMaker[0]) {
        gameObjectTypeFn();
        __rtti_si(__ti12CarIconMaker, "12CarIconMaker", __ti10GameObject);
    }
    return __ti12CarIconMaker;
}
}

void destroyCarIconMaker(CarIconMaker *maker, int flags) __asm__("_$_12CarIconMaker");
void destroyCarIconMaker(CarIconMaker *maker, int flags) {
    destroyGameObject(reinterpret_cast<GameObject *>(maker), flags);
}

extern "C" void *identityReplayOptionPtr(void *player) {
    return player;
}
