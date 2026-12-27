#include "core/graphics/flare_resource.h"
#include "core/graphics/model_resource.h"
#include "core/graphics/pgl.h"
#include "core/graphics/pgl_buffer.h"
#include "core/graphics/pgl_matrix.h"
#include "core/race/course_resource.h"
#include "core/race/race_course.h"
#include "core/race/rigid_body.h"
#include "core/system/pdistd_heap.h"
#include "gt3/edition.h"
#include "gt3/edition_manifest.h"
#include <stdlib.h>
#include <string.h>
#include "core/system/unit_arena_64.h"
#define RACE_MINIMAP_INLINE_DTOR
#include "core/hud/race_minimap.h"
#include "core/race/race_camera_base.h"
#include <new>

struct CourseInfoImage;
struct WheelAsset;
struct RaceScene;
struct RofsMount;

void relocateCourseInfo(CourseInfoImage *course);
extern "C" void relocateSceneLights(void *extension);
extern "C" void fixupModelGridSearch(ModelGridSearch *) __asm__("fixup__15ModelGridSearch");
extern "C" void fixupTransformTrackSet(TransformTrackSet *) __asm__("fixup__17TransformTrackSet");
extern BodyResource defaultBodyResource;

struct TransformTrackSet {
    void sample(void *target);
};

void drawAllModelPasses(ModelResource *model);
void beginAlternatePass(ModelPassHeader *model);
void drawAlternateParts(ModelPassHeader *model, int part);
void endAlternatePass(ModelPassHeader *model);
void drawAlternatePasses(ModelPassHeader *model);
void submitFlareGroups(FlareResource *resource, FlareClass *flare, int group);
extern "C" void initializePreviewChannels(ModelPassHeader *asset);
// These calls put the step in f12 before the channel in a1. EE EABI assigns
// floating point and integer arguments independently.
extern "C" void advanceModelChannels(ModelResource *, float step, int id)
    __asm__("advance__13ModelResourceif");
extern "C" void advancePreviewChannels(ModelPassHeader *asset, float step, int id)
    __asm__("updatePreviewChannels");
extern "C" void decrementPreviewChannels(ModelPassHeader *asset, int id);
void prepareWheelTexture(WheelAsset *asset);
void setSceneFogRange(float start, float end);
extern unsigned char databaseIoContext[];
extern "C" void readDatabaseFile(const char *path, void *buf, int size, int flag, void *ctx);
extern "C" unsigned long carDatabaseKey(const char *);

template <class T>
static inline void rebase(T *&pointer, int delta) {
    pointer = (T *)((char *)pointer + delta);
}

#define REBASE(type, ptr) do { (ptr) = (type)((char *)(ptr) + delta); } while (0)

#define RELOCATE(type, ptr, finish) do {               \
        if (ptr) {                                     \
            (ptr) = (type)((char *)(ptr) + delta);     \
            finish;                                    \
        }                                              \
    } while (0)

inline void BodyTable::relocate() {
    int delta = (unsigned)this - base;
    unsigned end = (unsigned)entries[0];
    int count;
    for (count = 0; (unsigned)((char *)&entries[count] - (char *)this) < end; ++count) {
        if (entries[count]) {
            rebase(entries[count], delta);
            BodyResource *body = entries[count];
            rebase(body->model, (int)body);
            body->model->fixup();
        }
    }
    if (count > 0) defaultBodyResource = *entries[0];
}

struct SceneCamera {
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual float getX();
    virtual float getY();
    virtual float getZ();
};

struct CourseFile {
    unsigned long long key;
    const char *name;
};

struct CourseDirectoryRef {
    char **image;
    unsigned offset;

    int count() const {
        return ((int *)(offset + (unsigned)*image))[1] - 1;
    }
    CourseDirectoryRef() {}
    CourseDirectoryRef(const CourseDirectoryRef &dir, int i) {
        image = dir.image;
        offset = ((unsigned *)(i * 4 + dir.offset + (unsigned)*image))[3];
    }
    const char *name() const {
        unsigned key = *(unsigned *)(*image + offset);
        return *image + (key & 0xffffff);
    }
};

CourseDirectoryRef lookupRofsPath(RofsMount *, const char *);

static inline CourseDirectoryRef openCourseDirectory(unsigned char *context, const char *path) {
    return lookupRofsPath((RofsMount *)(context + 16), path);
}

static inline void applyFog(SceneLightBlock *lights, float scale) {
    lights->fog.apply(scale);
}

int courseFileCount = 0;
CourseFile *courseFiles = 0;
#if GT3_LOCALIZED_TEXT
int courseDirectory = 0;
const char *courseDirectories[] = {
    GT3_HOME_COURSE_DIRECTORY, "courses/JP", "courses/US", "courses/UK", "courses/EU"
};
#endif

// Turn the file offsets of a freshly read course into pointers.
void CourseData::initialize() {
    int delta = (char *)this - (char *)base;
    base = this;
    RELOCATE(ModelResource *, mainModel, mainModel->fixup());
    RELOCATE(ModelGridSearch *, mainGrids[0], fixupModelGridSearch(mainGrids[0]));
    RELOCATE(ModelGridSearch *, mainGrids[1], fixupModelGridSearch(mainGrids[1]));
    RELOCATE(ModelGridSearch *, mainGrids[2], fixupModelGridSearch(mainGrids[2]));
    RELOCATE(ModelGridSearch *, extraGrid, fixupModelGridSearch(extraGrid));
    RELOCATE(ModelResource *, skyModel, skyModel->fixup());
    RELOCATE(ModelGridSearch *, skyGrid, fixupModelGridSearch(skyGrid));
    RELOCATE(ModelResource *, shadowModel, shadowModel->fixup());
    RELOCATE(ModelGridSearch *, shadowGrid, fixupModelGridSearch(shadowGrid));
    RELOCATE(ModelResource *, reflectModel, reflectModel->fixup());
    RELOCATE(ModelGridSearch *, reflectGrid, fixupModelGridSearch(reflectGrid));
    RELOCATE(ModelResource *, envModel, envModel->fixup());
    RELOCATE(ModelResource *, extraModel, extraModel->fixup());
    RELOCATE(ModelResource *, sideModels[0], sideModels[0]->fixup());
    RELOCATE(ModelResource *, sideModels[1], sideModels[1]->fixup());
    RELOCATE(ModelResource *, overlayModel, overlayModel->fixup());
    RELOCATE(CourseInfo *, info, relocateCourseInfo((CourseInfoImage *)info));
    RELOCATE(FlareResource *, flares, flares->relocate());
    RELOCATE(ModelPassHeader *, billboards, billboards->fixup());
    REBASE(void *, lights);
    RELOCATE(SceneLightBlock *, extension, relocateSceneLights(extension));
    RELOCATE(CourseMap *, map, map->relocate());
    RELOCATE(CourseCameraTable *, cameras, cameras->relocate());
    RELOCATE(TransformTrackSet *, tracks, fixupTransformTrackSet(tracks));
    RELOCATE(BodyTable *, bodies, bodies->relocate());
    if (tables[0]) rebase(tables[0], delta);
    if (tables[1]) rebase(tables[1], delta);
    if (tables[2]) rebase(tables[2], delta);
    if (tables[3]) rebase(tables[3], delta);
    if (texture) {
        rebase(texture, delta);
        relocateTexture(texture);
    }
    if (textureTable) rebase(textureTable, delta);
}

#if !defined(VERSION_JP)
extern "C" void shutdownCourseData(CourseData *) {
}
#endif

void CourseResource::prepareAndSample() {
    prepare();
    if (tracks != 0) {
        tracks->sample(trackState);
    }
}

void CourseResource::drawEnvironment() {
    drawEnvironmentModel(envModel);
}

void CourseResource::drawEnvironmentModel(ModelResource *model) {
    if (model) {
        pglPushAttrib(0x40);
        setSceneFogRange(0.0f, 1.0f);
        pglPushMatrix();
        pglClearTranslation();
        drawAllModelPasses(model);
        pglPopMatrix();
        pglPopAttrib();
    }
}

void CourseResource::drawExtraModel() {
    float matrix[16];
    pglPushAttrib(64);
    applyFog(lights, 0.01f);
    setHudWriteMask(0xff000000);
    pglClearColor(0);
    setHudDrawMode(3);
    setHudWriteMask(~0u);
    pglPushMatrix();
    pglStoreMatrix(matrix);
    pglLoadIdentity();
    scaleModel(0.01f, 0.01f, 0.01f);
    pglMultiplyMatrix(matrix);
    drawAllModelPasses(extraModel);
    pglPopMatrix();
    pglPopAttrib();
}

void drawSceneModel(RaceScene *scene, void *grid, void *camera, int flags) {
    SceneCamera *cam = (SceneCamera *)camera;
    float x = cam->getX();
    float y = cam->getY();
    float z = cam->getZ();
    const unsigned short *list;
    if (grid == 0) {
        list = 0;
    } else {
        list = ((ModelGridSearch *)grid)->find(x, y, z)->parts;
    }
    ((CourseResource *)scene)->drawMain(list, flags);
}

void CourseResource::drawMain(const unsigned short *list, int flags) {
    if (list != 0) {
        int count = *list++;
        mainModel->beginDraw();
        if (count != 0) {
            const unsigned short *p = list;
            int n = count;
            do {
                mainModel->drawParts(*p++);
            } while (--n != 0);
        }
        mainModel->endDraw();
        if (altPass != 0 && (flags & 1)) {
            beginAlternatePass(altPass);
            if (count != 0) {
                const unsigned short *p = list;
                int n = count;
                do {
                    drawAlternateParts(altPass, *p++);
                } while (--n != 0);
            }
            endAlternatePass(altPass);
        }
    } else {
        drawAllModelPasses(mainModel);
        drawAlternatePasses(altPass);
    }
    if (overlayModel != 0) {
        drawAllModelPasses(overlayModel);
    }
}

void CourseResource::drawShadow(float x, float y, float z) {
    const unsigned short *list = shadowGrid ? shadowGrid->find(x, y, z)->parts : 0;
    if (list != 0) {
        unsigned short count = *list++;
        shadowModel->beginDraw();
        if (count != 0) {
            const unsigned short *p = list;
            int n = count;
            do {
                shadowModel->drawParts(*p);
                ++p;
            } while (--n != 0);
        }
        shadowModel->endDraw();
    } else {
        drawAllModelPasses(shadowModel);
    }
}

void CourseResource::drawReflection(float x, float y, float z) {
    const unsigned short *list = reflectGrid ? reflectGrid->find(x, y, z)->parts : 0;
    if (list != 0) {
        unsigned short count = *list++;
        reflectModel->beginDraw();
        if (count != 0) {
            const unsigned short *p = list;
            int n = count;
            do {
                reflectModel->drawParts(*p);
                ++p;
            } while (--n != 0);
        }
        reflectModel->endDraw();
    } else {
        drawAllModelPasses(reflectModel);
    }
}

void CourseResource::drawFlares(FlareClass *cls, const unsigned short *list) {
    FlareResource *res = flares;
    if (list != 0) {
        int count = *list++;
        if (count != 0) {
            const unsigned short *p = list;
            int n = count;
            do {
                submitFlareGroups(res, cls, *p);
                ++p;
            } while (--n != 0);
        }
    } else {
        submitFlareGroups(res, cls, -1);
    }
}

void CourseResource::setChannelPhase(float phase) {
    advanceChannels(1, 100.0f);
    decrementChannels(1);
    advanceChannels(1, -phase);
    decrementChannels(1);
}

void CourseResource::prepare() {
    mainModel->prepare();
    extraModel->prepare();
    skyModel->prepare();
    shadowModel->prepare();
    initializePreviewChannels(altPass);
}

void CourseResource::advanceChannels(int id, float step) {
    advanceModelChannels(mainModel, step, id);
    advanceModelChannels(extraModel, step, id);
    advanceModelChannels(skyModel, step, id);
    advanceModelChannels(shadowModel, step, id);
    advancePreviewChannels(altPass, step, id);
}

void CourseResource::prepareTextures() {
    mainModel->prepareTextures();
    extraModel->prepareTextures();
    skyModel->prepareTextures();
    shadowModel->prepareTextures();
    prepareWheelTexture((WheelAsset *)altPass);
}

void CourseResource::decrementChannels(int id) {
    mainModel->decrementChannels(id);
    extraModel->decrementChannels(id);
    skyModel->decrementChannels(id);
    shadowModel->decrementChannels(id);
    decrementPreviewChannels(altPass, id);
}

int compareCourseFiles(const void *left, const void *right) {
    unsigned long long a = static_cast<const CourseFile *>(left)->key;
    unsigned long long b = static_cast<const CourseFile *>(right)->key;
    if (a < b)
        return -1;
    if (a > b)
        return 1;
    return 0;
}

#if GT3_LOCALIZED_TEXT
void selectCourseDirectory(int region) {
    courseDirectory = region;
}
#endif

void indexCourseFiles() {
    CourseDirectoryRef directory(openCourseDirectory(databaseIoContext, GT3_HOME_COURSE_DIRECTORY));
    if (0) {
        openCourseDirectory(databaseIoContext, "courses/.list");
    }
    courseFileCount = directory.count();
    courseFiles = (CourseFile *)pdistd::realloc(courseFiles, courseFileCount * sizeof(CourseFile));
    for (int i = 0; i < courseFileCount; ++i) {
        CourseDirectoryRef entry(directory, i);
        CourseFile *file = &courseFiles[i];
        file->name = entry.name();
        file->key = carDatabaseKey(file->name);
    }
    qsort(courseFiles, courseFileCount, sizeof(CourseFile), compareCourseFiles);
}

int findCourseFile(unsigned long long key) {
    int lo = 0, hi = courseFileCount;
    while (lo < hi) {
        int mid = (lo + hi) >> 1;
        const CourseFile *entry = courseFiles + mid;
        if (key == entry->key)
            return mid;
        if (key < entry->key)
            hi = mid;
        else
            lo = mid + 1;
    }
    return 0;
}

const char *courseFileName(unsigned long long key) {
    return courseFiles[findCourseFile(key)].name;
}

char *courseFilePath(unsigned long long key, char *path) {
#if GT3_LOCALIZED_TEXT
    strcpy(path, courseDirectories[courseDirectory]);
    strcat(path, "/");
#else
    strcpy(path, "courses/");
#endif
    strcat(path, courseFileName(key));
    return path;
}

void readCourseFile(unsigned long long key, void *buf) {
    char path[64];
    readDatabaseFile(courseFilePath(key, path), buf, 0xd00000, 1, databaseIoContext);
}

int listCourseFiles(const char ***result) {
    const char **names = static_cast<const char **>(pdistd::malloc(courseFileCount * sizeof(char *)));
    for (int i = 0; i < courseFileCount; ++i)
        names[i] = courseFiles[i].name;
    *result = names;
    return courseFileCount;
}

// Vestigial unreferenced .sdata words preceding car_icon_draw's constant 32.
#if !GT3_LOCALIZED_TEXT
int unusedCourseDirectoryPad = 0;
#endif
int unusedCourseFileSlot = 4;
