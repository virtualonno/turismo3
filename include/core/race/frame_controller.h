#ifndef CORE_RACE_FRAME_CONTROLLER_H
#define CORE_RACE_FRAME_CONTROLLER_H

#include "game/RaceBGMBase.h"

struct SceneEmitter;

struct FrameResource {
    unsigned char header[128];
    void *lights;
};

struct FrameOrganization {
    unsigned char settings[56];
    FrameResource **course;
};

struct FrameController {
    struct Slot {
        short adjust;
        void *(*call)(void *);
    } *dispatch;
    FrameOrganization *organization;
    void *dynamics;
    RaceBGMBase *music;
    unsigned char data[0x9784 - 16];
    int mode, audioMode;
    unsigned char settings[0x97c4 - 0x978c];
    SceneEmitter *emitter;
    unsigned char scene[0x9830 - 0x97c8];
    unsigned char flare[0xbc30 - 0x9830];
    unsigned char particles[0x60];
    unsigned char manager[0x14];
    unsigned char bodies[0x20];
    float fade, duration;

    void *get(int slot) { return dispatch[slot].call(reinterpret_cast<char *>(this) + dispatch[slot].adjust); }
    void update();
    void updateEffects(float time);
};

#endif
