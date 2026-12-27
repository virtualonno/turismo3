#ifdef __GNUG__
#pragma interface
#endif
#include "core/camera/menu_car_camera.h"
#include "core/garage/car_model_state.h"
#include "core/graphics/menu_tire.h"
#include "core/graphics/model_layout.h"
#include "core/graphics/pgl_packet.h"
#include "core/graphics/surface.h"
#include "core/menu/car_model_view.h"
#include "core/menu/car_preview_color_manager.h"
#include "core/menu/garage_wheel_model.h"
#include "core/menu/interrupt_lock.h"
#include "core/menu/menu_spring.h"
#include "core/menu/object.h"
#include "core/menu/page_manager.h"
#include "core/menu/scene_surfaces.h"
#include "core/race/car_physics.h"
#include "core/system/async_load.h"
#include "core/system/audio_rpc.h"
#include "core/system/control_registry.h"
#include "core/system/heap_operations.h"
#include "core/system/virtual_slot.h"
#include "core/menu/operator_base.h"
#include "core/menu/operator_list.h"
#include "core/menu/menu_vtable_slots.h"

void setCarModelResource(CarModelState *state, ModelResource *model, int relocate);

struct PdiAllocHeap;
PdiAllocHeap *currentMenuHeapAddress();
extern "C" int disableInterrupts();

struct AsyncLoadQueue {
    typedef void (*Callback)(void *, void *);
    void *loadInto(const char *path, void *target, Callback callback, void *context)
        __asm__("loadInto__15AsyncLoadBufferPCcPvPFPvPv_vT2");
};
AsyncLoadQueue *getAsyncLoadBuffer();
void clearAsyncLoadFlag(unsigned int param_0);
char *buildEntryProfile(unsigned long key, char *path, int variant);

extern "C" {
void updateOrbit__13MenuCarCamera(MenuCarCamera *, Control *);
void clearAsyncLoadFlag__FUi(void *);
void allocateSurfaces__Q29gt2k_menu17LoggerSurfacePair(SceneSurfaceView *view);
void drawCarPreviewPass(SceneSurfaceView *view, CarModelState *model, MenuTireModel *tires,
                        int color, int previousColor, float fade, float colorFade,
                        int reflected, int flags, int wheelsReady, int samples);
void wheelPath__FPcPCci(char *dst, const char *name, int flag);
int garageNamesMatch__FPCcT0(const char *a, const char *b);
void loadBody__Q29gt2k_menu15CarModelPreviewP15ModelBlockOwner(void *, void *);
void loadWheels__Q29gt2k_menu15CarModelPreviewP11WheelLayout(void *, void *);
void *transitiveTypeFn(void) __asm__("__tfQ29gt2k_menu10Transitive");
extern int transitiveTypeInfo[3] __asm__("__tiQ29gt2k_menu10Transitive");
}

extern void setCarModelFloat48(unsigned int state, float fade);
extern void releaseSceneSurfaces(unsigned int address);

int g_carSlotFlags[2];

struct CarPreviewView {
    int mode;
    MenuCarCamera *camera;
    unsigned char reserved[140];
    float centerX, centerY, width, halfHeight;
};

struct CarPreviewItem {
    unsigned char pad_0x00[40];
    float x;
    unsigned char pad_0x2c[8];
    float y, scaleX, scaleY;
    unsigned char previewState[528 - 64];
    CarPreviewView view;

    void setView(float fieldOfView, float pitch, float yaw);
    void updateBounds();
};

namespace gt2k_menu {

static inline void restoreInterrupts(int enabled) {
    if (enabled)
        EI();
}

static void *previewBuffers[2] = { 0, 0 };
static int previewUsers[2] = { 0, 0 };

void *acquirePreviewBuffer(int slot) {
    int enabled = disableInterrupts();
    if (!previewBuffers[slot])
        previewBuffers[slot] = pdistdAllocatorAllocate(currentMenuHeapAddress(), 0xa8000, 64);
    void *buffer = previewBuffers[slot];
    ++previewUsers[slot];
    restoreInterrupts(enabled);
    return buffer;
}

void freeCarMenuBuffer(void *ptr) {
    pdistdAllocatorFree(currentMenuHeapAddress(), ptr);
}

void releasePreviewBuffer(int slot) {
    int enabled = disableInterrupts();
    if (--previewUsers[slot] == 0) {
        typedef void (*LoadCallbackFn)(void *, void *);
        addLoadCallback(reinterpret_cast<LoadCallbackFn>(freeCarMenuBuffer), previewBuffers[slot], 0);
        previewBuffers[slot] = 0;
    }
    restoreInterrupts(enabled);
}

struct PreviewCarSetup {
    CarEngineSpec spec;
    CarParamsSub params;
};

struct CarModelPreview {
    unsigned char transform[196];
    MenuCarCamera camera;
    unsigned char display[692 - 196 - sizeof(MenuCarCamera)];
    const PreviewCarSetup *setup;
    float brightness;
    const char *previewKey;
    void *buffer;
    int options;
    ModelBlockOwner *block;
    CarModelState model;
    MenuTireState tires[4];
    int tiresBuilt;
    char bodyPath[64];
    char wheelPath[64];
    char wheelName[64];
    int loadMode, loadState;
    int bodyReady, wheelsReady;
    unsigned char colorOptions[16];
    int color, previousColor;
    MenuSpring colorFade;
    int slot;

    void setColor(int index);
    void buildTires(ModelBlockOwner *source);
    void loadBody(ModelBlockOwner *source);
    void bindBody(ModelBlockOwner *source);
    void loadWheels(WheelLayout *layout);
    void bindWheels(WheelLayout *layout);
};

class CarModelObject : public Transitive {
    MenuCarCamera camera;
    SceneSurfaceView view;
    void *setup;
    float brightness;
    const char *previewKey;
    void *buffer;
    int externalBuffer;
    void *block;
    CarModelState model;
    MenuTireModel tires[4];
    int tiresBuilt;
    char bodyPath[64], wheelPath[64], wheelName[64];
    int loadMode, loadState, bodyReady, wheelsReady, drawReflection;
    MenuSpring wheelFade;
    int color, previousColor;
    MenuSpring colorFade;
    int slot;
public:
    CarModelObject(int depth, void *preview, int slot, int buffer);
    void setPreviewKey(const char *key);
    void advanceLoad();
    virtual void onUpdate();
    virtual void onDraw();
    virtual ~CarModelObject();
};

static inline void limitPreviewFade(MenuSpring &fade, float limit) {
    if (fade.position > limit) {
        fade.position = limit;
        fade.velocity = 0.0f;
    }
}

static inline void advanceColorFade(MenuSpring &fade) {
    fade.velocity = -10.0f;
    fade.step(0.0f);
}

} // namespace gt2k_menu

void clearCarSlotFlags() {
    for (int i = 1; i >= 0; --i) {
        g_carSlotFlags[i] = 0;
    }
}

int anyCarSlotFlagSet() {
    for (int i = 0; i < 2; ++i) {
        if (g_carSlotFlags[i]) {
            return 1;
        }
    }
    return 0;
}

extern "C" int anyCarSlotFlagSet__Fv(gt2k_menu::CarModelPreview *preview);

namespace gt2k_menu {

CarModelObject::CarModelObject(int depth, void *preview, int slot, int suppliedBuffer)
    : view(reinterpret_cast<int>(preview), reinterpret_cast<int>(&camera)),
      setup(preview), brightness(0.0f), previewKey(0), buffer(0), externalBuffer(0), block(0),
      tiresBuilt(0), loadState(0), bodyReady(0), wheelsReady(0), drawReflection(1),
      color(0), previousColor(0), slot(slot) {
    if (!suppliedBuffer) {
        buffer = acquirePreviewBuffer(slot);
    } else {
        externalBuffer = 1;
        buffer = reinterpret_cast<void *>(suppliedBuffer);
    }
    view.setDepth(depth);
    bodyPath[0] = 0;
    wheelName[0] = 0;
    clearAsyncLoadFlag__FUi(getAsyncLoadBuffer());
}

CarModelObject::~CarModelObject() {
    if (!externalBuffer)
        releasePreviewBuffer(slot);
}

void CarModelObject::setPreviewKey(const char *key) {
    CarModelPreview *preview = reinterpret_cast<CarModelPreview *>(this);
    if (preview->previewKey == key)
        return;
    int enabled = disableInterrupts();
    preview->bodyReady = 0;
    preview->wheelsReady = 0;
    preview->previewKey = key;
    if (key) {
        unsigned long id =
            reinterpret_cast<CarPreviewColorManager *>(const_cast<PreviewCarSetup *>(preview->setup))->carId();
        if (id == 0) {
            preview->bodyPath[0] = 0;
            preview->previewKey = 0;
        } else {
            buildEntryProfile(id, preview->bodyPath, 2);
            preview->block = 0;
            preview->tiresBuilt = 0;
        }
    }
    preview->color = 0;
    preview->previousColor = 0;
    preview->camera.setup();
    preview->wheelName[0] = 0;
    preview->loadState = 0;
    g_carSlotFlags[preview->slot] = 0;
    restoreInterrupts(enabled);
}

void GarageWheelModel::setWheelName(const char *wheelName) {
    if (wheelName != 0) {
        if (garageNamesMatch__FPCcT0(name, wheelName)) {
            return;
        }
        strcpy(name, wheelName);
    } else {
        if (name[0] == '\0') {
            return;
        }
        name[0] = '\0';
    }
    int prev = disableInterrupts();
    if (name[0] != '\0') {
        wheelPath__FPcPCci(path, name, 1);
    }
    ready = 0;
    flag624 = 0;
    if (prev != 0) {
        EI();
    }
    if (state == 3) {
        state = 2;
        setPageMode(1);
    }
}

inline void CarModelPreview::setColor(int index) {
    if (color != index) {
        previousColor = color;
        color = index;
        colorFade.setPosition(1.0f);
    }
}

} // namespace gt2k_menu

void setCarBodyColor(void *body, int color) {
    static_cast<gt2k_menu::CarModelPreview *>(body)->setColor(color);
}

namespace gt2k_menu {

void CarModelPreview::buildTires(ModelBlockOwner *source) {
    if (!tiresBuilt) {
        TStripChunk *buffer = static_cast<TStripChunk *>(source->alignedEnd());
        for (int i = 0; i < 4; ++i) {
            MenuTireState &state = tires[i];
            state.base.tire.wheel = i;
            state.base.tire.layout = source->wheel;
            state.base.tire.shape = reinterpret_cast<TireShape *>(source->texture);
            state.base.wheelModel = source->model;
            const TransmissionParams &trans = setup->params.transmission;
            int axle = i >> 1;
            state.base.tire.setProfile(trans.tireWidth[axle], trans.tireRadius[axle], trans.tireSidewall[axle]);
            buffer = state.build(buffer, 30);
        }
        tiresBuilt = 1;
        wheelsReady = 1;
    }
}

void CarModelPreview::loadBody(ModelBlockOwner *source) {
    source->fixup();
    bindBody(source);
}

void CarModelPreview::bindBody(ModelBlockOwner *source) {
    block = source;
    setCarModelResource(&model, source->model, 0);
    if (!wheelName[0])
        buildTires(source);
    bodyReady = 1;
}

void CarModelPreview::loadWheels(WheelLayout *layout) {
    bindWheels(layout);
}

void CarModelPreview::bindWheels(WheelLayout *layout) {
    layout->fixup();
    buildTires(block);
}

void CarModelObject::advanceLoad() {
    CarModelPreview *preview = reinterpret_cast<CarModelPreview *>(this);
    if (!preview->previewKey) {
        preview->block = 0;
        return;
    }
    switch (preview->loadState) {
    case 0: {
        int enabled = disableInterrupts();
        if (!anyCarSlotFlagSet__Fv(preview)) {
            preview->loadState = 1;
            g_carSlotFlags[preview->slot] = 1;
        }
        restoreInterrupts(enabled);
        break;
    }
    case 1:
        preview->block = static_cast<ModelBlockOwner *>(getAsyncLoadBuffer()->loadInto(
            preview->bodyPath, preview->buffer, loadBody__Q29gt2k_menu15CarModelPreviewP15ModelBlockOwner, preview));
        if (preview->block) {
            if (preview->bodyReady) {
                if (preview->wheelName[0] && !preview->wheelsReady)
                    preview->loadState = 2;
                else
                    preview->loadState = 3;
            } else {
                clearAsyncLoadFlag((unsigned int)getAsyncLoadBuffer());
            }
        }
        break;
    case 2:
        if (preview->block) {
            if (getAsyncLoadBuffer()->loadInto(preview->wheelPath, preview->block->wheel,
                    loadWheels__Q29gt2k_menu15CarModelPreviewP11WheelLayout, preview))
                preview->loadState = 3;
        } else {
            preview->loadState = 0;
        }
        break;
    case 3:
        if (g_carSlotFlags[preview->slot])
            g_carSlotFlags[preview->slot] = 0;
        break;
    }
}

void CarModelObject::onUpdate() {
    Transitive::onUpdate();
    advanceColorFade(colorFade);
    advanceLoad();
    int ready;
    if (camera.getMode() == 6 || camera.getMode() == 7)
        ready = bodyReady;
    else
        ready = bodyReady && wheelsReady;
    if (ready) {
        updateOrbit__13MenuCarCamera(&camera, &defaultControl);
        switch (camera.getMode()) {
        case 0: case 1: case 2: case 3: case 9:
            wheelFade.force += (1.0f - wheelFade.getPosition()) * 2.0f;
            break;
        case 4: case 5: case 6: case 7: case 8: case 10: case 11:
            wheelFade.force += (1.0f - wheelFade.getPosition()) * 8.0f;
            break;
        }
        wheelFade.step(1.0f);
        limitPreviewFade(wheelFade, 1.0f);
    } else {
        camera.setup();
        wheelFade.setPosition(0.0f);
    }
    if (wheelFade.getPosition() < 1.0f)
        colorFade.setPosition(0.0f);
}

void CarModelObject::onDraw() {
    if (!m_visible || !previewKey || !bodyReady)
        return;
    int samples = 4;
    int reflectionSamples = 2;
    switch (camera.mode) {
    case 1: case 2:
        samples = 2;
        reflectionSamples = 1;
        break;
    case 0: case 3: case 4: case 5: case 6: case 7: case 8: case 9: case 10: case 11:
        break;
    }
    if (wheelFade.getPosition() < 0.8f)
        reflectionSamples = 1;
    CarModelState *body = &model;
    setCarModelFloat48(reinterpret_cast<unsigned int>(body), brightness);
    SceneSurfaceView *scene = &view;
    allocateSurfaces__Q29gt2k_menu17LoggerSurfacePair(scene);
    if (drawReflection) {
        drawCarPreviewPass(scene, body, tires, color, previousColor, wheelFade.getPosition(),
                           maximum(colorFade.getPosition(), 0.0f), 1, 0, wheelsReady, reflectionSamples);
    }
    drawCarPreviewPass(scene, body, tires, color, previousColor, wheelFade.getPosition(),
                       maximum(colorFade.getPosition(), 0.0f), 0, 0, wheelsReady, samples);
    releaseSceneSurfaces(reinterpret_cast<unsigned int>(scene));
}

} // namespace gt2k_menu

static inline gt2k_menu::CarModelView *carModelAt(unsigned int address) {
    return reinterpret_cast<gt2k_menu::CarModelView *>(address);
}

void *carModelViewCamera(unsigned int car);
void *carModelViewCamera(unsigned int car) {
    return carModelAt(car)->camera();
}

void carModelViewSetAngle(unsigned int car, float angle);
void carModelViewSetAngle(unsigned int car, float angle) {
    carModelAt(car)->angle = angle;
}

void CarPreviewItem::setView(float fieldOfView, float pitch, float yaw) {
    CarPreviewView *preview = &view;
    preview->camera->setProjection(-320.0f, 320.0f, -224.0f, 224.0f, 0.1f, 1000.0f, fieldOfView);
    preview->camera->setRotation(pitch, yaw);
}

void carModelViewSetSceneRaw0c(unsigned int car, unsigned int value);
void carModelViewSetSceneRaw0c(unsigned int car, unsigned int value) {
    carModelAt(car)->scene.raw0c = value;
}

void CarPreviewItem::updateBounds() {
    CarPreviewView *preview = &view;
    float left = x;
    float top = y * 0.5f;
    float width = scaleX;
    float height = scaleY * 0.5f;
    preview->centerX = left;
    preview->halfHeight = height;
    preview->width = width;
    preview->centerY = top;
}

void carModelViewSetDrawReflection(unsigned int car, unsigned int enabled);
void carModelViewSetDrawReflection(unsigned int car, unsigned int enabled) {
    carModelAt(car)->drawReflection = enabled;
}

void carModelViewSetCameraMode(unsigned int car, unsigned int mode) {
    carModelAt(car)->cameraMode = mode;
}

__asm__(".comm __tiQ29gt2k_menu3Car,12,8");

extern "C" {
extern int __tiQ29gt2k_menu3Car[3];

void *carTypeFn(void) __asm__("__tfQ29gt2k_menu3Car");
void slot___tfQ29gt2k_menu3Car() __asm__("__tfQ29gt2k_menu3Car");
void slot__$_Q29gt2k_menu14CarModelObject() __asm__("_$_Q29gt2k_menu14CarModelObject");
void slot_onUpdate__Q29gt2k_menu14CarModelObject() __asm__("onUpdate__Q29gt2k_menu14CarModelObject");
void slot_onDraw__Q29gt2k_menu14CarModelObject() __asm__("onDraw__Q29gt2k_menu14CarModelObject");
void slot_onTransitiveSlot6__Q29gt2k_menu10Transitive()
    __asm__("onTransitiveSlot6__Q29gt2k_menu10Transitive");
}

extern const VirtualSlot carModelObjectVtable[9] __asm__("_vt$Q29gt2k_menu14CarModelObject");
const VirtualSlot carModelObjectVtable[9] __attribute__((aligned(8))) = {
    VIRTUAL_SLOT(__tfQ29gt2k_menu3Car),
    VIRTUAL_SLOT(_$_Q29gt2k_menu14CarModelObject),
    VIRTUAL_SLOT(onUpdate__Q29gt2k_menu14CarModelObject),
    VIRTUAL_SLOT(onDraw__Q29gt2k_menu14CarModelObject),
    VIRTUAL_SLOT(onEvent__Q29gt2k_menu6Object),
    VIRTUAL_SLOT(onReserved__Q29gt2k_menu10Transitivei),
    VIRTUAL_SLOT(onTransitiveSlot6__Q29gt2k_menu10Transitive),
    VIRTUAL_SLOT(onStartHook__Q29gt2k_menu10Transitive),
    VIRTUAL_SLOT(onEndHook__Q29gt2k_menu10Transitive),
};

extern "C" void *carTypeFn(void) {
    if (!__tiQ29gt2k_menu3Car[0]) {
        transitiveTypeFn();
        __rtti_si(__tiQ29gt2k_menu3Car, "Q29gt2k_menu3Car", transitiveTypeInfo);
    }
    return __tiQ29gt2k_menu3Car;
}
