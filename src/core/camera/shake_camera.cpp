#include "gt3/compiler.h"
#include "core/camera/lap_shot.h"
#include "core/race/car_physics.h"
#include "core/race/loop_intervals.h"
#include "core/system/virtual_slot.h"
#include "core/system/unit_arena_64.h"
#include "core/race/race_camera_base.h"
#include <new>
#include "core/system/rtti_runtime.h"

extern const VirtualSlot loggerCameraVtable[];

extern "C" {
void destroyAutomountCamera(void *camera, int flags);
void *constructAutomountCamera(void *camera);
void *__tf15AutomountCamera(void);
extern int __ti15AutomountCamera[3];
}

extern "C" void *initShakeCamera(void *camera) {
    struct Cam {
        const VirtualSlot *vtable;
        signed char f04;
        signed char f05;
    };
    Cam *c = (Cam *)camera;
    constructAutomountCamera(c);
    c->vtable = loggerCameraVtable;
    c->f04 = 6;
    c->f05 = 6;
    return c;
}

extern "C" void releaseShakeCamera(void *camera, int flags) {
    *(reinterpret_cast<const VirtualSlot **>(camera)) = loggerCameraVtable;
    destroyAutomountCamera(camera, flags);
}

extern "C" void shakeCameraStartDefault(void *camera, void *course) {
    struct VEntry {
        short delta;
        short index;
        void (*call)(void *, void *, int, void *);
    };
    struct Cam {
        VEntry *vtable;
    };
    Cam *c = (Cam *)camera;
    VEntry *vt = c->vtable;
    vt[25].call((char *)c + vt[25].delta, course, -1, 0);
}

void LapShot::configure(void *context, int lapIndex, int car) {
    start(context, 0.0f);
    lap = lapIndex;
    target = car;
    mode = 3;
    duration = raceFramesPerSecond * 30;
    delay = raceFramesPerSecond * 3;
    scale = 0.5f;
}

struct ShotCourse {
    unsigned char header[56];
    RaceCourse *course;
};

struct ShotProgress {
    unsigned char header[56];
    float total, distance;
};

float shotDistance(LapShot *shot, ShotCourse *context, ShotProgress *progress) {
    if (shot->lap < 0) return progress->total;
    float distance = progress->distance;
    return distance + shot->lap * context->course->length();
}

extern "C" int updateLapShotZone(void *camera, void *race, void *input, void *car) {
    struct Cam {
        char pad[384];
        LoopInterval *zone;
        int lap;
        float ratio;
    };
    Cam *c = (Cam *)camera;
    int res = ((LapShot *)c)->update((ShotRace *)race, input, (ShotState *)car);
    if (c->zone != 0) {
        float pos = shotDistance((LapShot *)c, (ShotCourse *)race, (ShotProgress *)car);
        LoopInterval *z = c->zone;
        c->ratio = (pos - z->start) / (z->end - z->start);
    }
    return res;
}

extern "C" int lapShotZoneStatus(int mode, float ratio) {
    int ret = 0;
    if (mode == 0 || mode == 3) {
        if (ratio < 0.0f || ratio > 1.0f) {
            ret = 2;
        }
    } else {
        if (ratio < 0.0f || ratio > 1.0f) {
            ret = 1;
        }
    }
    return ret;
}

struct TrackShotEnd {
    unsigned char pad00[232];
    int phase, passed;
    unsigned char padf0[48];
    int finished;
    unsigned char pad124[100];
    float ratio;

    int check(void *race, int mode);
};

int TrackShotEnd::check(void *race, int mode) {
    int result = 0;
    if (finished) {
        return 2;
    }
    switch (phase) {
    case 2:
        if (passed) break;
        /* A shot that has not been passed yet ends on its range. */
    case 0:
        result = lapShotZoneStatus(mode, ratio);
        break;
    case 1:
        result = 2;
        if (passed) result = 0;
        break;
    case 3:
        result = lapShotZoneStatus(mode, ratio);
        if (!passed) result = 2;
        break;
    }
    return result;
}

ee_u64 matrixCameraTimerExpired(unsigned int param_0) {
    return (ee_s64)(int)*(unsigned int *)(unsigned char *)(param_0 + 240) < 1;
}

float matrixCameraBlendWeight(void) {
    return 1.0f;
}

__asm__(".comm __ti10HeliCamera,12,8");

extern "C" {
extern int __ti10HeliCamera[3];
void *__tf10HeliCamera(void);

void slot___tf10HeliCamera() __asm__("__tf10HeliCamera");
void slot_releaseShakeCamera() __asm__("releaseShakeCamera");
void slot_raceCameraBaseNoop() __asm__("raceCameraBaseNoop");
void slot_applyAutomountCameraMatrix__FUiUlUI80() __asm__("applyAutomountCameraMatrix__FUiUlUI80");
void slot_readVariableCameraPosX__FUi() __asm__("readVariableCameraPosX__FUi");
void slot_readVariableCameraPosY__FUi() __asm__("readVariableCameraPosY__FUi");
void slot_readVariableCameraPosZ__FUi() __asm__("readVariableCameraPosZ__FUi");
void slot_cameraBaseStoreProjectionMatrix() __asm__("cameraBaseStoreProjectionMatrix");
void slot_cameraBaseStoreViewMatrix() __asm__("cameraBaseStoreViewMatrix");
void slot_shakeCameraStartDefault() __asm__("shakeCameraStartDefault");
void slot_cameraStubReturnThreeTwo__Fv() __asm__("cameraStubReturnThreeTwo__Fv");
void slot_automountCameraFlags__FUi() __asm__("automountCameraFlags__FUi");
void slot_applyAutomountCameraFrustum() __asm__("applyAutomountCameraFrustum");
void slot_updateLapShotZone() __asm__("updateLapShotZone");
void slot_cameraStubReturnNegOneOne__Fv() __asm__("cameraStubReturnNegOneOne__Fv");
void slot_automountCameraIsActive__Fv() __asm__("automountCameraIsActive__Fv");
void slot_check__12TrackShotEndPvi() __asm__("check__12TrackShotEndPvi");
void slot_automountCameraTargetFlags() __asm__("automountCameraTargetFlags");
void slot_matrixCameraTimerExpired__FUi() __asm__("matrixCameraTimerExpired__FUi");
void slot_automountCameraInTransition__Fv() __asm__("automountCameraInTransition__Fv");
void slot_raceCameraBaseStubZeroA__Fv() __asm__("raceCameraBaseStubZeroA__Fv");
void slot_automountCameraCanCut__Fv() __asm__("automountCameraCanCut__Fv");
void slot_matrixCameraBlendWeight__Fv() __asm__("matrixCameraBlendWeight__Fv");
void slot_raceCameraBaseStubZeroB__Fv() __asm__("raceCameraBaseStubZeroB__Fv");
void slot_start__7LapShotPvf() __asm__("start__7LapShotPvf");
void slot_configure__7LapShotPvii() __asm__("configure__7LapShotPvii");
}

extern const VirtualSlot loggerCameraVtable[] = {
    VIRTUAL_SLOT(__tf10HeliCamera),
    VIRTUAL_SLOT(releaseShakeCamera),
    VIRTUAL_SLOT(raceCameraBaseNoop),
    VIRTUAL_SLOT(applyAutomountCameraMatrix__FUiUlUI80),
    VIRTUAL_SLOT(readVariableCameraPosX__FUi),
    VIRTUAL_SLOT(readVariableCameraPosY__FUi),
    VIRTUAL_SLOT(readVariableCameraPosZ__FUi),
    VIRTUAL_SLOT(cameraBaseStoreProjectionMatrix),
    VIRTUAL_SLOT(cameraBaseStoreViewMatrix),
    VIRTUAL_SLOT(shakeCameraStartDefault),
    VIRTUAL_SLOT(cameraStubReturnThreeTwo__Fv),
    VIRTUAL_SLOT(automountCameraFlags__FUi),
    VIRTUAL_SLOT(applyAutomountCameraFrustum),
    VIRTUAL_SLOT(updateLapShotZone),
    VIRTUAL_SLOT(cameraStubReturnNegOneOne__Fv),
    VIRTUAL_SLOT(automountCameraIsActive__Fv),
    VIRTUAL_SLOT(check__12TrackShotEndPvi),
    VIRTUAL_SLOT(automountCameraTargetFlags),
    VIRTUAL_SLOT(matrixCameraTimerExpired__FUi),
    VIRTUAL_SLOT(automountCameraInTransition__Fv),
    VIRTUAL_SLOT(raceCameraBaseStubZeroA__Fv),
    VIRTUAL_SLOT(automountCameraCanCut__Fv),
    VIRTUAL_SLOT(matrixCameraBlendWeight__Fv),
    VIRTUAL_SLOT(raceCameraBaseStubZeroB__Fv),
    VIRTUAL_SLOT(start__7LapShotPvf),
    VIRTUAL_SLOT(configure__7LapShotPvii),
};

extern "C" void *__tf10HeliCamera(void) {
    if (!__ti10HeliCamera[0]) {
        __tf15AutomountCamera();
        __rtti_si(__ti10HeliCamera, "10HeliCamera", __ti15AutomountCamera);
    }
    return __ti10HeliCamera;
}
