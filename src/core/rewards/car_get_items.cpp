#ifdef __GNUG__
#pragma implementation "cars_item.h"
#endif
#define CAR_GET_ITEMS_OWNER
#include "core/menu/operator_base.h"
#include "core/menu/operator_list.h"
#include "core/menu/smart_index_double_range.h"
#include "core/hud/prize_model_context_types.h"
#include "core/menu/paged_control_base.h"
#include "core/rewards/prize_control_base_type.h"
#include "car_get_control.h"
#include "cars_item.h"

namespace gt2k_menu {

class EventNameItem : public Item {
public:
    EventNameItem(const char *name, void *resources, void *rect) : Item(name, resources, rect) {}
};

struct CarGetMessageState;

struct CarGetMessageItem : Item {
    CarGetMessageState *state;

    CarGetMessageItem(CarGetMessageState *owner, int id, int data)
        : Item(id, data), state(owner) {}
    virtual void onUpdate();
    virtual void onDraw();
};

} // namespace gt2k_menu
#include "core/camera/showroom_camera.h"
#include "core/garage/garage_random.h"
#include "core/graphics/model_layout.h"
#include "core/graphics/model_resource.h"
#include "core/graphics/pgl.h"
#include "core/graphics/pgl_buffer.h"
#include "core/graphics/pgl_matrix.h"
#include "core/graphics/pgl_state.h"
#include "core/graphics/vram.h"
#include "core/graphics/vram_texture_buffer.h"
#include "core/race/show_room_car.h"
#include "core/system/pdistd_random.h"
#include "core/system/video_mode.h"
#include "gt3/edition.h"

extern "C" {
void adjustModelProjection(float offset);
void resetReplayOwner(void *navigation, int flag);
void projectModelDirection(float x, float y, float z);
void pglClearDepth(float depth);
void pglSetAmbient(int parameter, const float *value);
float raceTangent(float radians);
int showroomCameraFlagAt(ShowroomFbi *arr, int bit, int idx);
}

void drawHudTexturedQuad(TexTable *table);
void setCarModelResource(CarModelState *state, ModelResource *model, int relocate);
void setCarModelTint(float r, float g, float b, float a);
extern float carLightLevel;
namespace ModelSet {
void setSecondBinding(unsigned int binding);
}

struct CarGetModelHolder {
    const char *carCode;
    unsigned char pad04[4];
    CarModelState modelState;

    void draw();
};

struct CarGetWheelState {
    unsigned char pad00[0x40];
    MenuTireState tires[4];

    void drawWheels();
};

struct PrizeCarDimensions {
    unsigned char data[0x658];
    float radius[2], offset[2], width[2], sidewall[2];
};

namespace gt2k_menu {

static inline void setCameraActive(CarGetMenuCamera &cam, bool value) { cam.active = value; }

void computeCameraRotatedOffset(const char *cam, int step, float *outX, float *outZ);
extern void prepareCarPreviewA(void *data);
extern void prepareCarPreviewB(void *data);
extern Surface *g_loggerSurface;

// Ambient light of the model pass while the prize cars are drawn.
static float carGetGlobalAmbient[4];
static float carGetAmbient[4];
static float carGetDiffuse[4];
static float carGetSpecular[4];

inline void setPrizeVariant(CarModelState *state, int variant) { state->variant = variant; }

void TheCar::prepare(const char *code, ModelBlockOwner *source, int variant) {
    carCode = code;
    block = source;
    block->fixup();
    setCarModelResource(&model, block->model, 1);
    selectCarPreviewCode(getCarPreviewManager(), carCode);
    TStripChunk *buffer = static_cast<TStripChunk *>(block->alignedEnd());
    for (int i = 0; i < 4; ++i) {
        MenuTireState &state = reinterpret_cast<MenuTireState &>(tires[i]);
        state.base.tire.wheel = i;
        state.base.tire.layout = block->wheel;
        state.base.tire.shape = reinterpret_cast<TireShape *>(block->texture);
        state.base.wheelModel = block->model;
        PrizeCarDimensions *dimensions = reinterpret_cast<PrizeCarDimensions *>(getCarPreviewManager());
        int axle = i >> 1;
        float width = dimensions->width[axle];
        float radius = reinterpret_cast<PrizeCarDimensions *>(getCarPreviewManager())->radius[axle];
        float sidewall = reinterpret_cast<PrizeCarDimensions *>(getCarPreviewManager())->sidewall[axle];
        state.base.tire.setProfile(width, radius, sidewall);
        buffer = state.build(buffer, 30);
    }
    setPrizeVariant(&model, variant);
}

struct CarGetFade {
    unsigned char pad0[0x360];
    float alpha;
    unsigned char active;

    void step();
};

void CarGetFade::step() {
    if (active) {
        alpha = 1.0f;
    } else {
        alpha -= CAR_GET_FADE_STEP;
        if (alpha < 0.0f) {
            alpha = 0.0f;
        }
    }
}

extern "C" void setCarGetLighting(void *, MenuCarCamera *camera, float scale) {
    pglEnable(100);
    int index = showroomCameraIndex(camera);
    pglPushMatrix();
    if (showroomCameraFlagAt(showroomCameraTable(), 0, index)) {
        pglEnable(101);
        int i;
        float *values = showroomCameraValues(showroomCameraTable(), 4, index);
        for (i = 0; i < 4; ++i) carGetAmbient[i] = values[i] * scale;
        pglLightParameter(101, 0, carGetAmbient);
        values = showroomCameraValues(showroomCameraTable(), 8, index);
        for (i = 0; i < 4; ++i) carGetDiffuse[i] = values[i] * scale;
        pglLightParameter(101, 1, carGetDiffuse);
        values = showroomCameraValues(showroomCameraTable(), 12, index);
        for (i = 0; i < 4; ++i) carGetSpecular[i] = values[i] * scale;
        pglLightParameter(101, 4, carGetSpecular);
        pglLightParameter(101, 13, showroomCameraValues(showroomCameraTable(), 16, index));
    }
    pglPopMatrix();
}

void resetCarGetStates() {
    pglDisable(100);
    pglDisable(101);
}

void resetCarPreviewModel(char *preview) {
    prepareCarPreviewA(preview + 8);
    prepareCarPreviewB(preview + 8);
}

} // namespace gt2k_menu

void CarGetModelHolder::draw() {
    selectCarPreviewCode(getCarPreviewManager(), carCode);
    float baseY = reinterpret_cast<const PrizeCarDimensions *>(getCarPreviewManager())->radius[0];
    float rideY = reinterpret_cast<ShowRoomCar *>(getCarPreviewManager())->rideHeight(0, 0.0f, 0.0f);
    translateModel(0.0f, baseY - rideY, 0.0f);
    modelState.draw();
}

void CarGetWheelState::drawWheels() {
    for (int i = 0; i < 4; i++) {
        pglPushMatrix();
        float x = reinterpret_cast<ShowRoomCar *>(getCarPreviewManager())->wheelX(i, 0.0f, 0.0f);
        float y = reinterpret_cast<ShowRoomCar *>(getCarPreviewManager())->rideHeight(i, 0.0f, 0.0f);
        float z = reinterpret_cast<ShowRoomCar *>(getCarPreviewManager())->wheelZ(i, 0.0f, 0.0f);
        translateModel(x, y, z);
        float toe = reinterpret_cast<ShowRoomCar *>(getCarPreviewManager())->wheelToe(i, 0.0f, 0.0f) * 180.0f / 3.1415927f;
        float camber =
            reinterpret_cast<ShowRoomCar *>(getCarPreviewManager())->wheelCamber(i, 0.0f, 0.0f) * 180.0f / 3.1415927f;
        tires[i].drawWheel(toe, camber, 0.0f, 1, 1);
        pglPopMatrix();
    }
}

namespace gt2k_menu {

static inline float dimmed(float level, const float &component) { return component * level; }
static inline float weighted(float value, const float &weight) { return value * weight; }

static inline void aimSpinner(PrizeSpinner &spinner, char slot) { spinner.targetSlot = slot; }

// Draws the winning car from the prize odds and leaves the wheel aimed at it.
CarsItem::CarsItem(int count, unsigned id, void *data, void *nav, CarGetPage *control,
                   TexTable *texture, CarGetPage *owner)
    : Item(id, reinterpret_cast<int>(data)), spinner(count, 0), page(control), navigation(nav),
      texture(texture), owner(owner), frames(-1), reserved(0), count(count), phase(0) {
    int i;
    float total = 0.0f;
    for (i = 0; i < this->count; ++i) {
        TheCar &car = cars[i];
        const AwardCarModel &award = owner->awards[i];
        car.prepare(award.code, award.block, award.colorIndex);
        total += this->owner->odds[i];
    }
    // Japan draws from the shared generator; the later releases use the garage's saved one.
#if GT3_GARAGE_RANDOM_STREAM
    total = weighted(total, garageRandomAt(1));
#else
    total = weighted(total, pdistd::randFloat());
#endif
    float sum = 0.0f;
    aimSpinner(spinner, 0);
    for (i = 0; i < this->count; ++i) {
        sum += this->owner->odds[i];
        if (total <= sum) {
            aimSpinner(spinner, i);
            break;
        }
    }
    brightness = 1.0f;
    alpha = 0.0f;
    position = 0.0f;
    relocateTexture(this->texture);
    resetReplayOwner(navigation, 1);
    camera.setMode(9);
}

enum CarsPhase { CarsWait, CarsReveal, CarsSpin, CarsStop, CarsDim, CarsLeave, CarsGone };

struct CarPreviewDimensions {
    unsigned char header[26];
    short length;
    unsigned char body[6];
    short width;
};

void CarsItem::initOrbit() {
    float halfLengths[4], widths[4];
    for (int i = 0; i < count; ++i) {
        cars[i].selectPreview();
        float length = reinterpret_cast<CarPreviewDimensions *>(getCarPreviewManager())->length * 0.001f;
        float width = reinterpret_cast<CarPreviewDimensions *>(getCarPreviewManager())->width * 0.001f;
        halfLengths[i] = length * 0.5f;
        widths[i] = width;
    }
    owner->orbit.initialize(halfLengths, widths);
}

struct CarDisplay {
    unsigned char data[0xec8];
    float extent;
};

struct CarVisibility {
    unsigned char data[0x102c];
    CarDisplay *display;
    unsigned char motion[12];
    float position;

    int pastEdge() const;
    int isVisible() const;
};

int CarVisibility::pastEdge() const {
    if (position < -display->extent)
        return 1;
    return 0;
}

void CarsItem::onUpdate() {
    int current = -1;
    Item::onUpdate();
    spinner.step();
    owner->orbit.update();
    --frames;
    for (int i = 0; i < count; ++i) {
        int visible = 0;
        if (i == spinner.slot()) {
            visible = 1;
            current = i;
        }
        cars[i].setVisible(visible);
        cars[i].step();
    }
    camera.update(&owner->orbit, current, count);
    switch (phase) {
    case CarsWait:
        if (count == 1)
            frames = VideoFrameRate * 7 / 2;
        else
            frames = VideoFrameRate * 2;
        phase = CarsReveal;
    case CarsReveal:
        if (frames <= 0) {
            setCameraActive(camera, true);
            if (count == 1) {
                phase = CarsStop;
            } else {
                spinner.startSpin();
                frames = VideoFrameRate;
                phase = CarsSpin;
            }
        }
        break;
    case CarsSpin:
        if (frames <= 0) {
            spinner.startStop();
            phase = CarsStop;
        }
        break;
    case CarsStop:
        if (spinner.stopped())
            phase = CarsDim;
        break;
    case CarsDim:
        brightness -= 1.5f / VideoFrameRate;
        if (brightness < 0.0f) {
            brightness = 0.0f;
            owner->orbit.spinning = 1;
            setCameraActive(camera, true);
            phase = CarsLeave;
        }
        break;
    case CarsLeave: {
        position -= 3.0f / VideoFrameRate;
        float limit = -owner->orbit.width * 2.0f;
        if (position < limit) {
            position = limit;
            owner->finished = 1;
            resetReplayOwner(navigation, 0);
            phase = CarsGone;
        }
        break;
    }
    case CarsGone:
        break;
    }
    if (!isVisible()) {
        alpha += 2.0f / VideoFrameRate;
        if (alpha > 1.0f)
            alpha = 1.0f;
    } else {
        alpha = 0.0f;
    }
    owner->selection = spinner.slot();
}

int CarVisibility::isVisible() const {
    return !pastEdge();
}

void CarsItem::onDraw() {
    if (isVisible()) {
        drawRoulette();
    } else {
        drawPrize();
    }
}

void CarsItem::drawShadow(signed char index, float alpha, int positioned) {
    float x, z;
    computeCameraRotatedOffset(reinterpret_cast<const char *>(&owner->orbit), index, &x, &z);
    pglMatrixMode(1);
    pglPushMatrix();
    adjustModelProjection(0.005f);
    pglMatrixMode(0);
    pglPushMatrix();
    pglEnable(PGL_BLEND);
    pglAlphaFunc(68, 0.0f);
    pglDisable(PGL_ALPHA_TEST);
    pglDisable(15);
    if (positioned) {
        translateModel(x, 0.0f, z);
        setCameraParamFloat(owner->orbit.angles[index]);
    }
    pglPushMatrix();
    translateModel(0.0f, -0.005f, 0.0f);
    setCameraParamFloat(-owner->orbit.angles[index]);
    float radius = owner->orbit.diameter * 0.5f;
    scaleModel(radius, 1.0f, radius);
    pglColor4f(1.0f, 1.0f, 1.0f, alpha);
    pglDepthMask(0);
    drawHudTexturedQuad(static_cast<TexTable *>(m_texture));
    pglDepthMask(1);
    pglPopMatrix();
    pglDisable(PGL_BLEND);
    pglPopMatrix();
    pglMatrixMode(1);
    pglPopMatrix();
    pglMatrixMode(0);
}

static inline void getHalfScreenSize(float &width, float &height) {
    width = 320.0f;
    height = 224.0f;
}

static inline void setPrizeFrustum(float width, float height, float halfAngle) {
    float scale = raceTangent(halfAngle);
    setCameraFrustum(-width, width, -height, height, 0.1f, 1000.0f, width / scale);
}

// Sets the view for the prize cars: a 40-degree horizontal field.
static inline void projectPrizeCars() {
    pglMatrixMode(1);
    pglPushMatrix();
    pglLoadIdentity();
    // Europe reads the half extents through the helper; the other builds pass the constants.
#if GT3_PAL_VIDEO
    float width, height;
    getHalfScreenSize(width, height);
    setPrizeFrustum(width, height, 0.34906587f);
#else
    setPrizeFrustum(320.0f, 224.0f, 0.34906587f);
#endif
}

/* Draws every car on the turning ring, the chosen one last over a copy of the
   screen so that it can fade the others out. */
void CarsItem::drawRoulette() {
    carGetGlobalAmbient[0] = 0.0f;
    carGetGlobalAmbient[1] = 0.0f;
    carGetGlobalAmbient[2] = 0.0f;
    carGetGlobalAmbient[3] = 1.0f;
    pglPushAttrib(0x887);
    pglEnable(PGL_COLOR_CLAMP);
    pglEnable(PGL_DEPTH_TEST);
    pglEnable(17);
    pglEnable(15);
    pglDisable(14);
    pglDepthMask(1);
    pglBlendFunc(1, 1, 1, 1);
    pglDisable(PGL_FOG);
    carLightLevel = 0.6f;
    setCarModelTint(0.0f, 0.0f, 0.0f, 1.0f);
    Surface *screen = g_loggerSurface;
    Surface target(gGraphicsMemory.depth.front(), 0);
    Surface snapshot(*screen, 0);
    Surface reflection(0, 32, 32);
    reflection.bindDraw();
    pglClearColor(0x80000000U);
    setHudDrawMode(1);
    PglTexture textures[2];
    reflection.getTexture(textures);
    ModelSet::setSecondBinding(reinterpret_cast<unsigned int>(textures));
    target.setFieldMode(9);
    target.copyFrom(screen, 0, 0);
    snapshot.copyFrom(screen, 0, 0);
    target.getDisplayHeight();
    pglResetLighting();
    pglSetAmbient(0, carGetGlobalAmbient);
    target.bindDraw();
    GraphicsMemory &display = gGraphicsMemory;
    display.depth.front().bindDepth();
    pglClearDepth(1.0f);
    setHudDrawMode(2);
    projectPrizeCars();
    pglAspectRatio(VIDEO_ASPECT_RATIO);
    if (display.field)
        scaleModel(0.75f, 1.0f, 1.0f);
    pglMatrixMode(0);
    pglPushMatrix();
    pglLoadIdentity();
    camera.applyView();

    signed char order[4] = {0, 1, 2, 3};
    int i;
    for (i = 0; i < count; ++i) {
        int index = order[i];
        if (cars[index].visible) {
            order[i] = order[count - 1];
            order[count - 1] = index;
            break;
        }
    }
    for (i = 0; i < count; ++i) {
        int index = order[i];
        pglPushMatrix();
        float x, z;
        computeCameraRotatedOffset(reinterpret_cast<const char *>(&owner->orbit), index, &x, &z);
        translateModel(x, 0.0f, z);
        setCameraParamFloat(owner->orbit.angles[index]);
        TheCar &car = cars[index];
        if (car.visible) {
            pglTexParameter(3, 1);
            pglTexParameter(2, 1);
            pglTexEnv(0);
            pglDisable(PGL_DESTINATION_ALPHA_TEST);
            pglDisable(PGL_ALPHA_TEST);
            pglDepthMask(0);
            pglEnable(PGL_BLEND);
            pglAlphaFunc(100, 1.0f - brightness);
            pglColor(0x80ffffff);
            snapshot.bindTexture();
            pglTexRectf(0.0f, 0.0f, target.width, target.getDisplayHeight(), 0.0f, 0.0f,
                        snapshot.width, snapshot.height - 1);
            snapshot.release();
        } else {
            translateModel(0.0f, position, 0.0f);
        }
        drawShadow(index, car.alpha, 0);
        projectModelDirection(0.0f, 0.0f, 0.0f);
        setModelFactor(0, 0.0f);
        car.updateFlags();
        car.drawBody();
        car.drawWheels();
        setModelFactor(0, 1.0f);
        pglPopMatrix();
    }
    pglPopMatrix();
    pglMatrixMode(1);
    pglPopMatrix();
    pglClearDepth(1.0f);
    setHudDrawMode(2);
    pglDisable(PGL_DEPTH_TEST);
    screen->deflickerFrom(&target, 1, 0.8f);
    pglDisable(15);
    pglDisable(PGL_ANTIALIAS);
    pglDisable(PGL_ALPHA_TEST);
    pglDisable(PGL_BLEND);
    pglPopAttrib();
}

/* Draws the car that was won, lit by the showroom as it fades in. */
void CarsItem::drawPrize() {
    signed char selected = 0;
    for (int i = 0; i < count; ++i) {
        if (cars[i].visible) {
            selected = i;
            break;
        }
    }
    TheCar &car = cars[selected];
    // Japan fades to a fixed half level; the later releases use the showroom view's ambient.
#if GT3_SHOWROOM_AMBIENT_LIGHTING
    int view = showroomCameraIndex(&camera);
    const float *ambient = showroomCameraValues(showroomCameraTable(), 0, view);
    carGetGlobalAmbient[0] = dimmed(alpha, ambient[0]);
    carGetGlobalAmbient[1] = dimmed(alpha, ambient[1]);
    carGetGlobalAmbient[2] = dimmed(alpha, ambient[2]);
#else
    carGetGlobalAmbient[0] = dimmed(alpha, 0.5f);
    carGetGlobalAmbient[1] = dimmed(alpha, 0.5f);
    carGetGlobalAmbient[2] = dimmed(alpha, 0.5f);
#endif
    carGetGlobalAmbient[3] = 1.0f;
    pglPushAttrib(0x887);
    pglEnable(PGL_COLOR_CLAMP);
    pglEnable(17);
    pglEnable(15);
    pglDisable(14);
    pglDisable(PGL_DESTINATION_ALPHA_TEST);
    pglDepthMask(1);
    pglBlendFunc(1, 1, 1, 1);
    pglDisable(PGL_FOG);
    carLightLevel = 0.6f;
    setCarModelTint(0.0f, 0.0f, 0.0f, 1.0f);
    Surface *screen = g_loggerSurface;
    VramTextureBuffer buffer;
    buffer.upload(texture);
    ModelSet::setSecondBinding(reinterpret_cast<unsigned int>(texture->entries));
    Surface target(gGraphicsMemory.depth.front(), 0);
    target.setFieldMode(9);
    target.copyFrom(screen, 0, 0);
    target.bindDraw();
    pglBlendFunc(0, 0, 0, 1);
    pglColor(0x80000000);
    int width = target.width;
    int height = target.getDisplayHeight();
    pglFillRect(0, 0, width, height);
    pglBlendFunc(1, 1, 1, 1);
    target.getDisplayHeight();
    pglResetLighting();
    pglSetAmbient(0, carGetGlobalAmbient);
    target.bindDraw();
    GraphicsMemory &display = gGraphicsMemory;
    display.depth.front().bindDepth();
    pglClearDepth(1.0f);
    setHudDrawMode(2);
    projectPrizeCars();
    pglAspectRatio(VIDEO_ASPECT_RATIO);
    if (display.field)
        scaleModel(0.75f, 1.0f, 1.0f);
    pglMatrixMode(0);
    pglPushMatrix();
    pglLoadIdentity();
    camera.applyView();
    drawShadow(selected, 1.0f, 1);
    pglPushMatrix();
    float x, z;
    computeCameraRotatedOffset(reinterpret_cast<const char *>(&owner->orbit), selected, &x, &z);
    translateModel(x, 0.0f, z);
    setCameraParamFloat(owner->orbit.angles[selected]);
    setModelFactor(0, alpha);
    projectModelDirection(0.0f, 0.0f, 0.0f);
    car.applyLighting(&camera, alpha);
    car.updateFlags();
    car.drawBody();
    car.drawWheels();
    car.clearLighting();
    setModelFactor(0, 1.0f);
    pglPopMatrix();
    pglPopMatrix();
    pglMatrixMode(1);
    pglPopMatrix();
    pglClearDepth(1.0f);
    setHudDrawMode(2);
    pglDisable(PGL_DEPTH_TEST);
    screen->deflickerFrom(&target, 1, 0.8f);
    pglDisable(PGL_LIGHTING);
    pglDisable(15);
    pglDisable(PGL_ANTIALIAS);
    pglDisable(PGL_ALPHA_TEST);
    pglDisable(PGL_BLEND);
    pglPopAttrib();
}

struct CarGetMessageState {
    unsigned char pad[0xed5];
    unsigned char visible;
};

void CarGetMessageItem::onUpdate() {
    if (state != 0 && state->visible != 0) {
        Item::onUpdate();
    }
}

void CarGetMessageItem::onDraw() {
    if (state != 0 && state->visible != 0) {
        Item::onDraw();
    }
}

Item *createCarGetMessage(CarGetMessageState *page, unsigned resources, int, unsigned id) {
    unsigned int data = findPageItemResourceTexture(resources, id);
    CarGetMessageItem *item = new CarGetMessageItem(page, id, static_cast<int>(data));
    return item;
}

} // namespace gt2k_menu

