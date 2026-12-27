#include <new>
#include "ee_hw.h"
#include "gt3/compiler.h"
#include "gt3/edition.h"
#include "gt3/edition_manifest.h"
#include "core/camera/shot_bank.h"
#include "core/camera/shot_car.h"
#include "core/graphics/pgl.h"
#include "core/graphics/pgl_matrix.h"
#include "core/graphics/scene_light.h"
#include "core/graphics/surface.h"
#include "core/graphics/vram.h"
#include "core/race/course_resource.h"
#include "core/race/depth_of_field.h"
#include "core/race/r5900_math.h"
#include "core/race/race_entry.h"
#include "core/race/race_scene_view.h"
#include "core/system/video_mode.h"
#include "game/RacePS2Base.h"
#include "scene_grid.h"
#include "core/menu/operator_base.h"
#include "core/system/unit_arena_64.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#include "core/race/race_camera_base.h"
#include "core/menu/operator_list.h"

namespace ModelSet {
void setBoundsThreshold(float size);
void setProjectionScale(float scale);
void setDetailEnabled(int enabled);
void forceLevel(int level);
void setDrawFlags(int flags);
void setSecondBinding(unsigned int binding);
}

struct FontDisplay;
struct ParticleRenderer;
struct VignetteSettings;
struct FlareReadback;
struct FlareView;
struct BodyLists;
struct MeterStripSource;
struct TintedCar;
struct CarLightView;
struct CarEnvmapCamera;

extern FontDisplay hudFontDisplay;

int selectDisplayFont(FontDisplay *display, const char *name);
void drawParticleTrails(ParticleRenderer *renderer);
void drawSceneEmitter(SceneEmitter *, int) __asm__("drawSceneEmitter__FP12SceneEmitter");
void drawVignette(Surface *surface, VignetteSettings *target);
void blendDepthOfField(DepthOfField *field, Surface *target, Surface *source, Surface *depth, Surface *work, float weight, int singlePass);
void depthOfFieldSetFocalLength(unsigned, float, float);
float cameraDirectorClampedBlend(unsigned);
void captureSceneFade(void *, Surface *) __asm__("capture__13RaceSceneFade");
void drawSceneFade(void *, Surface *) __asm__("draw__13RaceSceneFadeP7Surface");
void drawBodies(BodyLists *) __asm__("draw__9BodyLists");
void setBodyUpVector(const float *up);
void drawSceneModel(RaceScene *scene, void *grid, void *camera, int flags);
void drawRaceSurface(Surface *);
int secondaryFrontActive(ShotBank *bank);
void setFlareReadbackMode(unsigned, unsigned);
void finishFlareReadback(FlareReadback *pass);
void drawFlares(FlareView *view);
int testBodyBounds(float *low, float *high);
void beginMeterStrips(MeterStripSource *source);
void applyCarLights(TintedCar *car);
void applyCarLight(TintedCar *car, int index);
void applyCarLightTint(TintedCar *car);
void drawCarLightMask(TintedCar *, Surface *target, Surface *source, CarLightView *, int viewed)
    __asm__("drawCarLightMask__FP9TintedCarP7SurfaceT1P12CarLightView");
void sampleEntryChannel(RaceEntryCar *, float delta) __asm__("sampleChannel__12RaceEntryCarif");
void sampleEntryMode(RaceEntryCar *, int mode, float value, float delta, int count)
    __asm__("sampleMode__12RaceEntryCariiff");
bool isRaceCarVisible(const MapCar *, float time);
void uploadTireTexture();
void releaseTireTexture();

extern "C" {
void pglClearColor4f(float red, float green, float blue, float alpha);
void pglClearDepth(float depth);
void pglDrawLinei(int x0, int y0, int x1, int y1);
void pglSetReadMode(int mode);
void pglSetTextureTransform(const float *matrix);
void pglBlendBuffers(int mode, float factor);
void pglUncachedPackets(unsigned);
void pglClutOffset(int offset);
void pglClutLoad(int mode);
void pglClutBase(int base, int format);
void setHudDrawMode(int mask);
void setHudFade(int, int);
void clearRaceDisplayAlpha(unsigned);
void setupOverlayProjection(ShotBank *, void *, Surface *);
void applyColorGrade(float red, float green, float blue, float low, float high, float saturation, int work);
void applyReflectionMatrix(const float *);
void initializeFlareView(void *, Surface *);
void drawParticleLayer(void *, Surface *, int);
void drawParticleList(void *particles, int mode);
void renderShotEnvmap(Surface *, CourseResource *, void *, int, float);
void post__14RaceEventQueueiii(void *, int, int, int);
void processCourse(void *, void *);
void finishMeterStrips(MeterStripSource *source);
void prepareCarLighting(struct CarPassLighting *, CourseResource *, SceneCarState *, float);
void *getRoot__Q29gt2k_menu10RenderBase(void *);
struct CarPassModel *identityCarModelPtr(void *);
int mapCarStatus(MapCar *map);
void notifyEntryActivity(SceneEntry *);
void notifyActiveEntry(SceneEntry *, float delta);
void centerEnvmapOnCar(CarEnvmapCamera *, MapCar *, float fraction);
void destroyCameraBase(void *camera, int flags) __asm__("_$_10CameraBase");
void createFadeClut(int base) __asm__("uploadIdentityClut");
void captureColorPlanes(int red, int green, int blue, int width, int height, int work)
    __asm__("prepareIndexedPass");
}

static inline float limitBlend(float blend, float maximum) {
    return ee_min_s(blend, maximum);
}

static inline float surfaceAspect(const Surface &surface) {
    if (surface.hasViewport)
        return (float)surface.viewportHeight / surface.viewportWidth;
    return (float)surface.getDisplayHeight() / surface.width;
}

static inline int hasGradeOverride(const ShotBank *bank) {
    return bank->overrideOrigin || bank->overrideBounds;
}

struct ViewEntries {
    int count, capacity;
    RaceEntryCar **cars;
};

struct ViewRace {
    unsigned char settings[24];
    ViewEntries *entries;
    unsigned char status[56 - 28];
    CourseResource **course;
    unsigned char options[112 - 60];
    int hideBodies;
};

// Walks a race's cars through their owner, as the later builds' separate flare pass does.
struct ViewEntrants {
    ViewRace *race;

    ViewEntrants(ViewRace *owner) : race(owner) {}
    int size() const { return race->entries->count; }
    RaceEntryCar *at(int i) const { return race->entries->cars[i]; }
};

struct RaceViewCamera {
    virtual ~RaceViewCamera();
    virtual void applyProjection();
    virtual void applyView();
    virtual float x();
    virtual float y();
    virtual float z();
    virtual void v7();
    virtual void v8();
    virtual void v9();
    virtual void setFarClip(float distance);
    virtual float focusDistance();
    virtual int flags();
    virtual int acceptsEntry(ViewRace *race, int index);
    virtual int hasFrontView();
};

struct RaceViewDispatch {
    virtual ~RaceViewDispatch();
    virtual void v2();  virtual void v3();  virtual void v4();  virtual void v5();  virtual void v6();
    virtual RaceViewCamera *camera();
    virtual void v8();  virtual void v9();  virtual void v10(); virtual void v11(); virtual void v12();
    virtual void v13(); virtual void v14(); virtual void v15(); virtual void v16(); virtual void v17();
    virtual void v18(); virtual void v19(); virtual void v20(); virtual void v21(); virtual void v22();
    virtual void v23(); virtual void v24(); virtual void v25(); virtual void v26(); virtual void v27();
    virtual void v28(); virtual void v29(); virtual void v30(); virtual void v31(); virtual void v32();
    virtual void v33(); virtual void v34(); virtual void v35(); virtual void v36(); virtual void v37();
    virtual void v38(); virtual void v39(); virtual void v40(); virtual void v41(); virtual void v42();
    virtual void v43(); virtual void v44(); virtual void v45(); virtual void v46(); virtual void v47();
    virtual void v48();
    virtual void drawCourse();
    virtual void drawShadows(Surface *color, Surface *reflection);
    virtual void drawCarsPass(Surface *reflection, int detail, int flags, float delta);
    virtual void v52();
    virtual void v53();
    virtual void drawFront(Surface *color, int mode);
#if GT3_CAR_FRAME_SCENE_PASS
    virtual void drawEntryFlares(float delta);
#endif
    virtual void drawCourseFlares();
};

struct RaceViewport : RaceViewDispatch {
    ViewRace *race;
    unsigned char state[0x9784 - 8];
    int mode;
    unsigned char settings[0x97c4 - 0x9788];
    SceneEmitter *emitter;
    unsigned char reserved97c8[4];
    DepthOfField focus;
    unsigned char flare[0xbc30 - 0x9830];
    unsigned char particles[0x60];
    unsigned char trails[0x14];
    unsigned char bodies[0x20];
    float fadeLevel, fadeDuration;
    unsigned char fadeHistory;
    unsigned char stateAfterFade[0xc6f4 - 0xbccd];
    ViewBounds mirror;
    virtual ~RaceViewport();
    void drawScene(Surface *target);
    void drawViewport(Surface *target, int simple, float scale);
};

struct ScenePostSettings {
    unsigned header[4];
    unsigned char gradeFlags, lensFlags;
    unsigned short options;
    unsigned char rest[2352 - 20];
    float fNumber, focalLength, minimumDistance;

    unsigned long colorGradeFlags() const { return gradeFlags; }
};

enum { courseEventId = GT3_RACE_COURSE_EVENT };

struct CourseVisionHeader {
    unsigned char pad00[8];
    int visionList;
};

struct BasicCourseOrg {
    unsigned char pad00[56];
    CourseVisionHeader **courseSlot;
};

struct RaceBasicCourseLayout {
    unsigned char pad00[4];
    BasicCourseOrg *org;
};

struct SceneRace {
    int options[6];
    SceneGrid *grid;
    char settings[28];
    CourseResource **course;
};

// The cars on a race's grid, looked up through the race on every access.
struct SceneEntrants {
    SceneRace *race;

    SceneEntrants(SceneRace *source) : race(source) {}
    int size() const { return race->grid->count; }
    RaceEntryCar *at(int index) const { return race->grid->entries[index]; }
};

struct ScenePassCamera {
    virtual ~ScenePassCamera();
    virtual void applyProjection();
    virtual void applyView();
    virtual float x();
    virtual float y();
    virtual float z();
    virtual void v7();
    virtual void v8();
    virtual void v9();
    virtual void v10();
    virtual void v11();
    virtual void v12();
    virtual int targets(SceneRace *race, int index);
};

struct ScenePassController {
    virtual ~ScenePassController();
    virtual void v2();  virtual void v3();  virtual void v4();  virtual void v5();  virtual void v6();
    virtual ScenePassCamera *camera();
    virtual void v8();  virtual void v9();  virtual void v10(); virtual void v11(); virtual void v12();
    virtual void v13(); virtual void v14(); virtual void v15(); virtual void v16(); virtual void v17();
    virtual void v18(); virtual void v19(); virtual void v20(); virtual void v21(); virtual void v22();
    virtual void v23(); virtual void v24(); virtual void v25(); virtual void v26(); virtual void v27();
    virtual void v28(); virtual void v29(); virtual void v30(); virtual void v31(); virtual void v32();
    virtual void v33(); virtual void v34(); virtual void v35(); virtual void v36(); virtual void v37();
    virtual void v38(); virtual void v39(); virtual void v40(); virtual void v41(); virtual void v42();
    virtual void v43(); virtual void v44(); virtual void v45(); virtual void v46(); virtual void v47();
    virtual void v48(); virtual void v49(); virtual void v50(); virtual void v51();
    virtual void drawEntryShadows(int detail, float delta);
    virtual void drawActivityShadows(float delta);
};

struct RaceScenePasses : ScenePassController {
    SceneRace *race;
    char view[0x9830 - 8];
    unsigned char flareState[0xbcf0 - 0x9830];

    virtual ~RaceScenePasses();
    void drawCarMeters();
#if GT3_CAR_FRAME_SCENE_PASS
    void processCarFrames(float delta);
#endif
    void drawCourseFlares();
    void drawCars(Surface *surface, int detail, int flags, float delta);
    void drawShadows(Surface *surface, int detail);
    void drawReflections(Surface *surface);
};

struct CarPassLighting {
    unsigned char channels[560];
    int count, flags, envmap;
    SceneLightBlock *lights;
    float shade, gain;
};

struct CarPassModel {
    int state, flags, detail;
    float threshold;
};

struct CarEnvmapCamera {
    unsigned char state[100];
    CarEnvmapCamera() __asm__("initEnvmapCamera");
    ~CarEnvmapCamera() { destroyCameraBase(this, 2); }
};

static inline void setDetailDistance(SceneEntry *entry, float distance) {
    identityCarModelPtr(entry->activity + 4)->threshold = distance;
}

struct MirrorRace {
    unsigned char data[56];
    CourseResource **course;
};

struct MirrorCamera {
    virtual ~MirrorCamera();
    virtual void applyProjection();
    virtual void applyView();
    virtual void v4(); virtual void v5(); virtual void v6();
    virtual void v7(); virtual void v8(); virtual void v9();
    virtual void setFarClip(float distance);
};

struct MirrorDispatch {
    virtual ~MirrorDispatch();
    virtual void v2();  virtual void v3();  virtual void v4();  virtual void v5();  virtual void v6();
    virtual MirrorCamera *camera();
    virtual void v8();  virtual void v9();  virtual void v10(); virtual void v11(); virtual void v12();
    virtual void v13(); virtual void v14(); virtual void v15(); virtual void v16(); virtual void v17();
    virtual void v18(); virtual void v19(); virtual void v20(); virtual void v21(); virtual void v22();
    virtual void v23(); virtual void v24(); virtual void v25(); virtual void v26(); virtual void v27();
    virtual void v28(); virtual void v29(); virtual void v30(); virtual void v31(); virtual void v32();
    virtual void v33(); virtual void v34(); virtual void v35(); virtual void v36(); virtual void v37();
    virtual void v38(); virtual void v39(); virtual void v40(); virtual void v41(); virtual void v42();
    virtual void v43(); virtual void v44(); virtual void v45(); virtual void v46(); virtual void v47();
    virtual void v48(); virtual void v49(); virtual void v50();
    virtual void drawCarsPass(Surface *reflection, int detail, int flags, float delta);
};

struct RaceMirror : MirrorDispatch {
    MirrorRace *race;
    unsigned char state[0xbc30 - 8];
    unsigned char particles[0xc6f4 - 0xbc30];
    ViewBounds mirror;
    virtual ~RaceMirror();
    void drawMirror(Surface *target, int simple);
};

struct RaceSceneFade {
    unsigned char scene[0xbcc4];
    float level, duration;
    enum { width = 640, height = VideoHeight / 2, planeSize = width * height };
    void capture();
    void draw(Surface *target);
};

void drawRacePs2BaseFrame(void *object, int target) {
    RacePS2Base *race = static_cast<RacePS2Base *>(object);
    Surface *surface = reinterpret_cast<Surface *>(target);
    if (race->active != 0) {
        race->drawScene(surface);
        race->drawOverlay(surface);
        race->v47(surface);
    }
}

// The full-size view uses the current depth buffer, then copies depth for the
// post-processing passes. Japan processes each car here and starts with a longer fade.
void RaceViewport::drawScene(Surface *target) {
    CourseResource *course = *race->course;
    SceneLightBlock *lights = course->lights;
    RaceViewCamera *shot = camera();
    ShotBank *bank = reinterpret_cast<ShotBank *>(shot);
    ScenePostSettings *effects = reinterpret_cast<ScenePostSettings *>(lights);
    Surface color(gGraphicsMemory.depth.front(), 0);
    GraphicsMemory &display = gGraphicsMemory;
    color.setFieldMode(display.enabled ? 9 : 0);
    ModelSet::setBoundsThreshold(lights->boundsThreshold);
    Surface reflection(2, 256, 256);
    renderShotEnvmap(&reflection, course, shot, color.base, 0.0f);
    color.bindDraw();
    display.depth.front().bindDepth();
    pglClearColor(0);
    setHudDrawMode(3);
    pglMatrixMode(1);
    pglLoadIdentity();
    shot->setFarClip(lights->extent);
    shot->applyProjection();
    pglAspectRatio(VIDEO_ASPECT_RATIO);
    if (display.field) scaleModel(0.75f, 1.0f, 1.0f);
    ModelSet::setProjectionScale(1.0f);
    pglMatrixMode(0);
    pglLoadIdentity();
    shot->applyView();
    lights->apply();
    course->drawEnvironmentModel(course->envModel);
    lights->finishFlare(reinterpret_cast<FlareClass *>(flare));
    course->drawExtraModel();
    setHudDrawMode(2);
    drawRaceSurface(&color);
    drawCourse();
    if (course->shadowModel) drawShadows(&color, &reflection);
    if (!race->hideBodies) {
        setBodyUpVector(lights->lights[0].position);
        drawBodies(reinterpret_cast<BodyLists *>(bodies));
    }
    clearRaceDisplayAlpha(0x80000000);
    drawCarsPass(&reflection, -1, 1, 0.0f);
    if (!mode && shot->hasFrontView() && secondaryFrontActive(bank)) {
        float zoom = 1.3f;
        mirror.set(zoom, 200.0f, 20.0f * VIDEO_VERTICAL_SCALE, 240.0f, 64.0f * VIDEO_VERTICAL_SCALE);
        drawFront(&color, 0);
    }
    setFlareReadbackMode((unsigned)flare, 0);
    initializeFlareView(flare, &color);
    lights->applySource(reinterpret_cast<FlareSource *>(flare));
    if (lights->maskBits(0x8000)) {
#if GT3_CAR_FRAME_SCENE_PASS
        drawEntryFlares(0.0f);
#else
        lights->applyProfile(reinterpret_cast<FlareProfile *>(flare));
        ViewRace *current = race;
        ViewEntrants entrants(current);
        int count = entrants.size();
        for (int i = 0; i < count; ++i) {
            RaceEntryCar *car = entrants.at(i);
            if (shot->acceptsEntry(current, i)) car->processFrame(flare, 0.0f);
        }
#endif
    }
    if (lights->maskBits(0x200000)) drawCourseFlares();
    finishFlareReadback(reinterpret_cast<FlareReadback *>(flare));
    drawParticleTrails(reinterpret_cast<ParticleRenderer *>(trails));
    Surface depth(*target, 49);
    depth.copyFrom(&gGraphicsMemory.depth.front(), 0, 0);
    if (mode && (effects->lensFlags & 1)) {
        target->bindDraw();
        pglEnable(5);
        pglDisable(6);
        Surface work(gGraphicsMemory.fieldDepth);
        work.setFormat(1);
        DepthOfField &lens = focus;
        depthOfFieldSetFocalLength((unsigned)&lens, effects->focalLength, 1.333f);
        lens.fNumber = effects->fNumber;
        float distance = shot->focusDistance();
        lens.focusDistance = distance < effects->minimumDistance ? effects->minimumDistance : distance;
        lens.updateProjection();
        blendDepthOfField(&lens, target, &color, &depth, &work,
                          gGraphicsMemory.fieldOffset, gGraphicsMemory.enabled);
    } else {
        pglDisable(5);
        target->deflickerFrom(&color, gGraphicsMemory.enabled, gGraphicsMemory.fieldOffset);
    }
    color.release();
    target->bindDraw();
    depth.bindDepth();
    pglPushMatrix();
    pglClearTranslation();
    int flags = shot->flags();
    if (lights->maskBits(0x20) && (flags & 0x2000)) {
        pglUncachedPackets(2);
        drawSceneEmitter(emitter, target->base);
        pglUncachedPackets(0);
    }
    pglPopMatrix();
    drawParticleLayer(particles, &depth, 0);
    drawFlares(reinterpret_cast<FlareView *>(flare));
    if (!mode ? (effects->colorGradeFlags() >> 7) : hasGradeOverride(bank)) {
        float grade[6];
        bank->bounds(reinterpret_cast<ShotBounds *>(lights), grade);
        Surface work(0, 128, 32);
        target->bindDraw();
        target->bindTexture();
        pglColor(0x808080);
        applyColorGrade(grade[2], grade[3], grade[4], grade[0], grade[1], grade[5], work.base);
    }
    pglDisable(5);
    if (mode && lights->maskBits(0x40))
        drawVignette(target, reinterpret_cast<VignetteSettings *>(lights));
    target->bindDraw();
    selectDisplayFont(&hudFontDisplay, 0);
    setupOverlayProjection(bank, race, target);
    if (!fadeHistory) {
        fadeDuration = GT3_SCENE_FADE_DURATION;
        captureSceneFade(this, target);
    } else if (bank->mode) {
        fadeDuration = bank->blend;
        captureSceneFade(this, target);
    }
    drawSceneFade(this, target);
    if (bank->projectionActive) {
        target->bindRead();
        gGraphicsMemory.color.back().bindDraw();
        setHudWriteMask(0xffffff);
        pglDepthMask(0);
        float blend = cameraDirectorClampedBlend((unsigned)bank);
        pglBlendBuffers(5, limitBlend(blend, 0.8f));
        setHudWriteMask(~0u);
        pglDepthMask(1);
    }
    pglDisable(15);
    pglDisable(4);
    pglDisable(3);
    pglDisable(6);
    fadeHistory = (fadeHistory << 1) | 1;
}

extern "C" void beforeRaceBasicDraw(void) {}

extern "C" void processBasicRaceCourse__FP9RaceBasicPv(char *raceObj, void *arg) {
    BasicCourseOrg *race = reinterpret_cast<RaceBasicCourseLayout *>(raceObj)->org;
    CourseVisionHeader *course = *race->courseSlot;
    if (!course->visionList)
        post__14RaceEventQueueiii(reinterpret_cast<char *>(race) + 132, courseEventId, (int)"VisionList is invalid or empty", 0);
    processCourse(raceObj + 0xbcd0, arg);
}

// On the Japanese build the view itself filters the cars for the flare pass;
// later builds dispatch that pass through the renderer's virtual table.
void RaceViewport::drawViewport(Surface *target, int simple, float scale) {
    CourseResource *course = *race->course;
    SceneLightBlock *lights = course->lights;
    RaceViewCamera *shot = camera();
    Surface color;
    color.setFormat(0);
    color.setSize(target->viewportWidth, target->viewportHeight);
    color.setFieldMode(gGraphicsMemory.enabled ? 9 : 0);
    color.allocate();
    Surface depth;
    depth.setFormat(49);
    depth.setSize(target->viewportWidth, target->viewportHeight);
    depth.setFieldMode(gGraphicsMemory.enabled ? 9 : 0);
    depth.setBase(gGraphicsMemory.fieldDepth.base);
    ModelSet::setBoundsThreshold(lights->boundsThreshold);
    Surface reflection(2, 256, 256);
    if (!simple || !lights->maskBits(0x100000)) {
        renderShotEnvmap(&reflection, course, shot, color.base, 0.0f);
    } else {
        reflection.bindDraw();
        pglClearColor(0x80000000U);
        setHudDrawMode(1);
    }
    color.bindDraw();
    depth.bindDepth();
    pglClearColor(0);
    setHudDrawMode(3);
    pglMatrixMode(1);
    pglLoadIdentity();
    shot->setFarClip(simple ? lights->extent * 0.5f : lights->extent);
    shot->applyProjection();
    GraphicsMemory &display = gGraphicsMemory;
    pglAspectRatio(VIDEO_ASPECT_RATIO);
    if (display.field) scaleModel(0.75f, 1.0f, 1.0f);
    scaleModel(surfaceAspect(*target) * 1.428514f * scale, scale, 1.0f);
    ModelSet::setProjectionScale(1.0f);
    pglMatrixMode(0);
    pglLoadIdentity();
    shot->applyView();
    lights->apply();
    course->drawEnvironmentModel(course->envModel);
    lights->finishFlare(reinterpret_cast<FlareClass *>(flare));
    course->drawExtraModel();
    setHudDrawMode(2);
    drawRaceSurface(&color);
    ModelSet::setDetailEnabled(1);
    ModelSet::forceLevel(simple ? 2 : -1);
    if (simple)
        drawSceneModel(reinterpret_cast<RaceScene *>(course), course->simpleGrid, shot,
                       reinterpret_cast<int *>(course->lights)[3892 / 4]);
    else
        drawSceneModel(reinterpret_cast<RaceScene *>(course), course->grid, shot,
                       reinterpret_cast<int *>(course->lights)[3888 / 4]);
    ModelSet::setDetailEnabled(0);
    if (course->shadowModel)
        drawShadows(&color, &reflection);
    clearRaceDisplayAlpha(0x80000000);
    drawCarsPass(&reflection, simple ? -1 : 0, 0, 0.0f);
    if (!simple && !race->hideBodies) {
        setBodyUpVector(lights->lights[0].position);
        drawBodies(reinterpret_cast<BodyLists *>(bodies));
    }
    if (!mode && shot->hasFrontView() && secondaryFrontActive(reinterpret_cast<ShotBank *>(shot)))
        drawFront(&color, 1);
    setFlareReadbackMode((unsigned)flare, 1);
    initializeFlareView(flare, &color);
    lights->applySource(reinterpret_cast<FlareSource *>(flare));
    if (lights->maskBits(0x8000) && !lights->maskBits(0x400000)) {
#if GT3_CAR_FRAME_SCENE_PASS
        drawEntryFlares(0.0f);
#else
        lights->applyProfile(reinterpret_cast<FlareProfile *>(flare));
        ViewRace *current = race;
        ViewEntrants entrants(current);
        int count = entrants.size();
        for (int i = 0; i < count; ++i) {
            RaceEntryCar *car = entrants.at(i);
            if (shot->acceptsEntry(current, i)) car->processFrame(flare, 0.0f);
        }
#endif
    }
    if (lights->maskBits(0x200000) && !lights->maskBits(0x400000))
        drawCourseFlares();
    finishFlareReadback(reinterpret_cast<FlareReadback *>(flare));
    drawParticleLayer(particles, &depth, 1);
    drawFlares(reinterpret_cast<FlareView *>(flare));
    pglDisable(5);
    target->deflickerFrom(&color, gGraphicsMemory.enabled, gGraphicsMemory.fieldOffset);
    pglDisable(15);
    pglDisable(5);
}

void drawRaceScene(RaceSceneView *view) {
    RaceScene *scene = *view->course->scene;
    void *camera = view->camera();
    ModelSet::setDetailEnabled(1);
    ModelSet::forceLevel(-1);
    drawSceneModel(scene, scene->model, camera, reinterpret_cast<int *>(scene->lights)[3888 / 4]);
    ModelSet::setDetailEnabled(0);
}

bool isRaceCarVisible(const MapCar *car, float time) {
    float low[4], high[4];
    float x = car->positionX(time);
    float y = car->positionY(time);
    float z = car->positionZ(time);
    low[0] = x - 4.0f;
    low[1] = y - 4.0f;
    low[2] = z - 4.0f;
    high[0] = x + 4.0f;
    high[1] = y + 4.0f;
    high[2] = z + 4.0f;
    return testBodyBounds(low, high) != 0;
}

// Draws the visible cars from the farthest to the nearest. A car of status 2 has a draw mode
// of its own, and the car that the camera follows gets half the model threshold.
void RaceScenePasses::drawCars(Surface *surface, int detail, int flags, float delta) {
    ModelSet::setDrawFlags(1);
    uploadTireTexture();
    CourseResource *course = *race->course;
    SceneLightBlock *lights = course->lights;
    ScenePassCamera *viewCamera = camera();
    SceneGrid *grid = race->grid;
    float x = viewCamera->x();
    float y = viewCamera->y();
    float z = viewCamera->z();
    grid->sortByDistance(x, y, z);
    PglTexture textures[2];
    Surface reflection;
    reflection = *surface;
    if (static_cast<CourseInfo *>(course->trackState)->localLighting) reflection.allocate();
    reflection.getTexture(textures);
    ModelSet::setSecondBinding(reinterpret_cast<unsigned int>(textures));
    ShotBank *shots = reinterpret_cast<ShotBank *>(viewCamera);
    SceneEntry *viewed = reinterpret_cast<SceneEntry *>(shots->channels[shots->current].selection.targets[0]);
    for (SceneEntry *entry = grid->last; entry; entry = entry->previous) {
        if (!entry->activityEnabled) continue;
        MapCar *body = reinterpret_cast<MapCar *>(entry->car);
        int status = mapCarStatus(body);
        if (!shots->needsTargetChange(reinterpret_cast<ShotRace *>(race),
                                      reinterpret_cast<CameraTarget *>(entry))) continue;
        if (status < 2) continue;
        if (!isRaceCarVisible(body, delta)) continue;
        if (status == 2) {
            notifyEntryActivity(entry);
            pglDrawMode(2);
        }
        RaceEntryCar *car = reinterpret_cast<RaceEntryCar *>(entry);
        identityCarModelPtr(getRoot__Q29gt2k_menu10RenderBase(entry->activity))->detail = detail;
        if (entry == viewed) setDetailDistance(entry, lights->detailDistance * 0.5f);
        else setDetailDistance(entry, lights->detailDistance);
        CarPassLighting light;
        prepareCarLighting(&light, course, reinterpret_cast<SceneCarState *>(body), 0.0f);
        if (light.envmap) {
            CarEnvmapCamera envmap;
            centerEnvmapOnCar(&envmap, body, 0.0f);
            drawCarLightMask(reinterpret_cast<TintedCar *>(&light), &reflection, surface,
                             reinterpret_cast<CarLightView *>(&envmap), entry == viewed);
        }
        for (int i = 0; i < light.count; ++i) {
            applyCarLight(reinterpret_cast<TintedCar *>(&light), i);
            sampleEntryChannel(car, delta);
        }
        if (lights->applyAlpha()) car->sampleTrigger(delta);
        applyCarLightTint(reinterpret_cast<TintedCar *>(&light));
        car->sampleState(delta);
        applyCarLights(reinterpret_cast<TintedCar *>(&light));
        car->enableSample(delta);
        if (detail > 0)
            car->sampleValue(lights->sampleValue, delta);
        else if (entry == viewed)
            sampleEntryMode(car, flags != 0, lights->sampleValue, delta, detail);
        else
            sampleEntryMode(car, flags ? 2 : 0, lights->sampleValue, delta, detail);
        notifyActiveEntry(entry, 0.0f);
        pglDrawMode(0);
    }
    ModelSet::setSecondBinding(0);
    ModelSet::setDrawFlags(0);
    releaseTireTexture();
}

// Renders the shadows into a map of their own, softens it by drawing it onto itself half a
// texel off in alternate directions, and lays the result over the scene.
void RaceScenePasses::drawShadows(Surface *surface, int detail) {
    CourseResource *course = *race->course;
    SceneLightBlock *lights = course->lights;
    ScenePassCamera *viewCamera = camera();
    if (course->reflectModel) {
        setHudWriteMask(0xff000000);
        pglClearColor(0);
        setHudDrawMode(1);
        setHudWriteMask(~0u);
        float x = viewCamera->x();
        float y = viewCamera->y();
        float z = viewCamera->z();
        course->drawReflection(x, y, z);
    }
    pglPushAttrib(2247);
    Surface map(0, lights->shadowWidth, lights->shadowHeight);
    Surface depth(map, 49);
    map.bindDraw();
    depth.bindDepth();
    ModelSet::setProjectionScale(1.0f);
    pglClearColor(0);
    setHudDrawMode(3);
    lights->shadowFog.apply(1.0f);
    float x = viewCamera->x();
    float y = viewCamera->y();
    float z = viewCamera->z();
    course->drawShadow(x, y, z);
    clearRaceDisplayAlpha(0x80000000);
    if (lights->lightMask & 0x10000) drawEntryShadows(detail, 0.0f);
    if (lights->lightMask & 0x20000) drawActivityShadows(0.0f);
    if (lights->shadowPasses) {
        map.bindTexture();
        pglTexParameter(3, 1);
        pglTexParameter(2, 1);
        pglDisable(5);
        pglDisable(4);
        pglDisable(6);
        pglDisable(8);
        pglColor(0x80ffffff);
        for (int i = 0; i < lights->shadowPasses; ++i) {
            float offset = i & 1 ? 0.5f : -0.5f;
            pglTexRect(0.0f, 0.0f, map.width, map.getDisplayHeight(),
                       0.0f + offset, 0.0f + offset, map.width + offset, map.height + offset);
            pglTexFlush();
        }
    }
    pglPopAttrib();
    ModelSet::setProjectionScale(1.0f);
    map.bindTexture();
    pglTexParameter(3, 1);
    pglTexParameter(2, 1);
    pglDisable(5);
    pglDisable(4);
    pglEnable(6);
    pglDisable(8);
    pglAlphaFunc(lights->shadowAlphaTest, 0.0f);
    pglColor(0x80ffffff);
    float offset = lights->shadowPasses & 1 ? 0.0f : -0.5f;
    pglTexRect(0.0f, 0.0f, surface->width, surface->getDisplayHeight(),
               0.0f + offset, 0.0f + offset, map.width + offset, map.height + offset);
}

void RaceScenePasses::drawReflections(Surface *surface) {
    ModelSet::setDrawFlags(1);
    pglSetReadMode(1);
    pglEnable(20);
    float viewMatrix[16];
    pglStoreMatrix(viewMatrix);
    ScenePassCamera *viewCamera = camera();
    SceneGrid *grid = race->grid;
    CourseResource *course = *race->course;
    float x = viewCamera->x();
    float y = viewCamera->y();
    float z = viewCamera->z();
    grid->sortByDistance(x, y, z);
    PglTexture textures[2];
    surface->getTexture(textures);
    ModelSet::setSecondBinding(reinterpret_cast<unsigned int>(textures));
    ShotBank *shots = reinterpret_cast<ShotBank *>(viewCamera);
    for (SceneEntry *entry = grid->last; entry; entry = entry->previous) {
        if (!shots->needsTargetChange(reinterpret_cast<ShotRace *>(race),
                                      reinterpret_cast<CameraTarget *>(entry))) continue;
        SceneCarState *state = entry->car;
        if (state->hidden) continue;
        CarPassLighting light;
        prepareCarLighting(&light, course, state, 0.0f);
        pglPushMatrix();
        RaceEntryCar *car = reinterpret_cast<RaceEntryCar *>(entry);
        car->advanceActivity(0.0f);
        pglPushMatrix();
        pglInvertRigidMatrix();
        applyReflectionMatrix(viewMatrix);
        float transform[16];
        pglStoreMatrix(transform);
        pglSetTextureTransform(transform);
        pglPopMatrix();
        applyCarLights(reinterpret_cast<TintedCar *>(&light));
        void *activity = reinterpret_cast<unsigned char *>(car) + 0x11f8;
        identityCarModelPtr(getRoot__Q29gt2k_menu10RenderBase(activity))->detail = 2;
        car->enableSample(0.0f);
        car->sampleValue((*race->course)->lights->sampleValue, 0.0f);
        pglPopMatrix();
    }
    ModelSet::setSecondBinding(0);
    pglDisable(20);
    pglSetReadMode(0);
    ModelSet::setDrawFlags(0);
}

void RaceScenePasses::drawCarMeters() {
    ModelSet::setDrawFlags(1);
    ShotBank *shots = reinterpret_cast<ShotBank *>(camera());
    SceneGrid *grid = race->grid;
    (*race->course)->lights->applyFlareLight(reinterpret_cast<FlareClass *>(flareState));
    beginMeterStrips(reinterpret_cast<MeterStripSource *>(flareState));
    for (SceneEntry *entry = grid->last; entry; entry = entry->previous) {
        SceneCarState *state = entry->car;
        if (shots->needsTargetChange(reinterpret_cast<ShotRace *>(race),
                                     reinterpret_cast<CameraTarget *>(entry)) && !state->hidden) {
            RaceEntryCar *car = reinterpret_cast<RaceEntryCar *>(entry);
            pglPushMatrix();
            car->advanceActivity(0.0f);
            car->finishFrame(flareState, 0.0f);
            pglPopMatrix();
        }
    }
    finishMeterStrips(reinterpret_cast<MeterStripSource *>(flareState));
}

// Renders the rear view into the mirror's rectangle, flipped along the view axis,
// and outlines it.
void RaceMirror::drawMirror(Surface *target, int simple) {
    Surface view(*target);
    view.setViewport((int)mirror.left, (int)mirror.top, (int)mirror.width, (int)mirror.height);
    CourseResource *course = *race->course;
    SceneLightBlock *lights = course->lights;
    MirrorCamera *rear = camera();
    pglPushAttrib(2247);
    pglSetReadMode(1);
    pglMatrixMode(1);
    pglPushMatrix();
    pglMatrixMode(0);
    pglPushMatrix();
    Surface reflection(2, 64, 64);
    reflection.bindDraw();
    pglClearColor(0x80000000U);
    setHudDrawMode(1);
    view.bindDraw();
    pglMatrixMode(1);
    pglLoadIdentity();
    rear->setFarClip(simple ? 60.0f : 120.0f);
    rear->applyProjection();
    GraphicsMemory &display = gGraphicsMemory;
    pglAspectRatio(VIDEO_ASPECT_RATIO);
    if (display.field)
        scaleModel(0.75f, 1.0f, 1.0f);
    float scale = mirror.depth;
    scaleModel(surfaceAspect(view) * 1.428514f * scale, scale, 1.0f);
    ModelSet::setProjectionScale(1.0f);
    pglMatrixMode(0);
    pglLoadIdentity();
    scaleModel(1.0f, 1.0f, -1.0f);
    rear->applyView();
    lights->apply();
    reinterpret_cast<SceneFog *>(reinterpret_cast<unsigned char *>(lights) + 2704)->apply(1.0f);
    pglClearColor4f(0.0f, 0.0f, 0.0f, 0.0f);
    setHudDrawMode(3);
    course->drawEnvironmentModel(course->environment);
    setHudDrawMode(2);
    ModelSet::setDetailEnabled(1);
    ModelSet::forceLevel(2);
    if (simple && course->mirrorModel)
        drawSceneModel(reinterpret_cast<RaceScene *>(course), course->mirrorModel, rear,
                       reinterpret_cast<int *>(course->lights)[3896 / 4]);
    else
        drawSceneModel(reinterpret_cast<RaceScene *>(course), course->sceneModel, rear,
                       reinterpret_cast<int *>(course->lights)[3896 / 4]);
    ModelSet::setDetailEnabled(0);
    clearRaceDisplayAlpha(0x80000000);
    drawCarsPass(&reflection, 2, 0, 0.0f);
    drawParticleList(particles, 1);
    pglDisable(5);
    pglDisable(4);
    int right = view.viewportWidth - 1;
    int bottom = view.viewportHeight - 1;
    pglColor(0);
    pglDrawLinei(0, 0, 0, bottom);
    pglDrawLinei(0, bottom, right, bottom);
    pglDrawLinei(right, bottom, right, 0);
    pglDrawLinei(right, 0, 0, 0);
    pglEnable(5);
    pglClearDepth(0.0f);
    setHudDrawMode(2);
    pglClearDepth(1.0f);
    pglMatrixMode(1);
    pglPopMatrix();
    pglMatrixMode(0);
    pglPopMatrix();
    pglSetReadMode(0);
    pglPopAttrib();
}

extern "C" void clearRaceDisplayAlpha(unsigned color) {
    setHudWriteMask(0xff000000);
    pglClearColor(color);
    setHudDrawMode(1);
    setHudWriteMask(~0u);
}

void drawRaceSurface(Surface *surface) {
    setHudDrawMode(2);
    surface->bindTexture();
    pglTexParameter(3, 0);
    pglTexParameter(2, 0);
    pglEnable(5);
    pglEnable(4);
    setHudBlend(1);
    setHudBlendAmount(7, 0.0f);
    setHudWriteMask(0);
    setHudFade(1, 255);
    pglTexRect(0.0f, 0.0f, surface->width, surface->getDisplayHeight(),
               0.0f, 0.0f, surface->width, surface->height);
    pglDisable(4);
    setHudBlend(3);
    setHudWriteMask(0xffffff);
}

// The Japanese build has no such pass.
#if GT3_CAR_FRAME_SCENE_PASS
void RaceScenePasses::processCarFrames(float delta) {
    SceneRace *scene = race;
    ScenePassCamera *viewCamera = camera();
    (*race->course)->lights->applyProfile(reinterpret_cast<FlareProfile *>(flareState));
    SceneEntrants entrants(scene);
    int count = entrants.size();
    for (int i = 0; i < count; ++i) {
        RaceEntryCar *car = entrants.at(i);
        if (viewCamera->targets(scene, i))
            car->processFrame(flareState, delta);
    }
}
#endif

void RaceScenePasses::drawCourseFlares() {
    CourseResource *course = *race->course;
    ScenePassCamera *viewCamera = camera();
    (*race->course)->lights->applyLayers(reinterpret_cast<FlareClass *>(flareState));
    float x = viewCamera->x();
    float y = viewCamera->y();
    float z = viewCamera->z();
    const unsigned short *parts = course->partsAt(x, y, z);
    course->drawFlares(reinterpret_cast<FlareClass *>(flareState), parts);
}

void RaceSceneFade::capture() {
    Surface work(0, 64, 128);
    int red = gGraphicsMemory.bufferBase;
    int green = red + planeSize;
    int blue = red + 2 * planeSize;
    gGraphicsMemory.color.back().bindTexture();
    captureColorPlanes(red, green, blue, width, height, work.base);
    float remaining = 1.0f - (1.0f / VideoFrameRate) / duration;
    level = eeMaxf(remaining, 0.0f);
}

void RaceSceneFade::draw(Surface *target) {
    if (level > 0.0f) {
        target->bindDraw();
        Surface palette(0, 64, 32);
        int base = palette.base;
        createFadeClut(base);
        pglTexFlush();
        pglColor(0x80ffffff);
        pglClutBase(base, 0);
        pglClutOffset(0);
        pglClutLoad(4);
        pglDisable(5);
        pglDisable(4);
        pglDisable(3);
        pglDisable(8);
        pglEnable(6);
        pglAlphaFunc(100, level * level * level);
        pglDepthMask(0);
        pglTexSize(width, height);
        pglTexParameter(4, 2);
        pglTexParameter(5, 2);
        pglTexRegion(0, 0, width - PglTexture::clampAdjustment);
        pglTexRegion(1, 0, height - PglTexture::clampAdjustment);
        pglTexParameter(2, 0);
        pglTexParameter(3, 0);
        int red = gGraphicsMemory.bufferBase;
        int green = red + planeSize;
        int blue = red + 2 * planeSize;
        pglTexImage(0, red, 27, width);
        setHudWriteMask(0xff);
        pglTexRect(0.0f, 0.0f, width, VideoHeight, 0.0f, 0.0f, width, height);
        pglTexImage(0, green, 27, width);
        setHudWriteMask(0xff00);
        pglTexRect(0.0f, 0.0f, width, VideoHeight, 0.0f, 0.0f, width, height);
        pglTexImage(0, blue, 27, width);
        setHudWriteMask(0xff0000);
        pglTexRect(0.0f, 0.0f, width, VideoHeight, 0.0f, 0.0f, width, height);
        setHudWriteMask(0xffffffff);
        pglDepthMask(1);
        pglTexParameter(2, 1);
        pglTexParameter(3, 1);
#if !GT3_CAR_FRAME_SCENE_PASS
        float remaining = level - (1.0f / VideoFrameRate) / duration;
        level = eeMaxf(remaining, 0.0f);
#endif
    }
}

extern "C" void *identityRaceBasicPlayer(void *player) { return player; }
