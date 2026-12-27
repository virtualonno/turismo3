#ifndef CORE_RACE_COURSE_RESOURCE_H
#define CORE_RACE_COURSE_RESOURCE_H

#include "core/graphics/model_resource.h"
#include "core/graphics/scene_light.h"

struct FlareClass;
struct FlareResource;
struct ModelPassHeader;
struct TransformTrackSet;

struct ModelGridCell {
    const unsigned short *parts;
};

struct ModelGridSearch {
    ModelGridCell *find(float x, float y, float z);
};

struct CourseResource {
    void *header;
    ModelResource *mainModel;
    ModelGridSearch *grid;
    void *sceneModel;
    ModelGridSearch *simpleGrid;
    ModelResource *skyModel;
    unsigned char pad18[4];
    void *mirrorModel;
    unsigned char pad20[4];
    ModelResource *shadowModel;
    ModelGridSearch *shadowGrid;
    unsigned char pad2c[8];
    ModelResource *reflectModel;
    ModelGridSearch *reflectGrid;
    unsigned char pad3c[24];
    ModelResource *envModel;
    ModelResource *extraModel;
    unsigned char pad5c[4];
    ModelResource *environment;
    unsigned char pad64[8];
    ModelResource *overlayModel;
    void *trackState;
    FlareResource *flares;
    ModelPassHeader *altPass;
    unsigned char pad7c[4];
    SceneLightBlock *lights;
    unsigned char pad84[8];
    TransformTrackSet *tracks;

    const unsigned short *partsAt(float x, float y, float z) const {
        if (!grid) return 0;
        return grid->find(x, y, z)->parts;
    }

    void drawEnvironment();
    void drawExtraModel();
    void drawEnvironmentModel(ModelResource *model);
    void setChannelPhase(float phase);
    void advanceChannels(int id, float step);
    void prepare();
    void prepareAndSample();
    void prepareTextures();
    void decrementChannels(int id);
    void drawMain(const unsigned short *list, int flags);
    void drawShadow(float x, float y, float z);
    void drawReflection(float x, float y, float z);
    void drawFlares(FlareClass *cls, const unsigned short *list);
};

#endif
