#ifndef CORE_RACE_RACE_SCENE_VIEW_H
#define CORE_RACE_RACE_SCENE_VIEW_H

#include "core/graphics/scene_light.h"
#include "core/system/virtual_slot.h"

struct RaceScene {
    char header[8];
    void *model;
    char state[116];
    SceneLightBlock *lights;
};

struct SceneCourse {
    char header[56];
    RaceScene **scene;
};

struct RaceViewSettings {
    unsigned long words[130];
};

struct SceneController {
    const VirtualSlot *vtable;
    void *camera() {
        const VirtualSlot &slot = vtable[7];
        return reinterpret_cast<void *(*)(void *)>(slot.function)(
            reinterpret_cast<char *>(this) + slot.adjust);
    }
};

struct RaceSceneView : SceneController {
    SceneCourse *course;
    char state[0xbcf0 - 8];
    struct {
        char data[1448];
        RaceViewSettings settings;
        void saveTo(RaceViewSettings *out) { *out = settings; }
    } music;
};

#endif
