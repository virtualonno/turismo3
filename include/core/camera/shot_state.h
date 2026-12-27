#ifndef CORE_CAMERA_SHOT_STATE_H
#define CORE_CAMERA_SHOT_STATE_H

struct CameraTarget;
struct CameraCurve;
class RaceCourse;

struct RaceBase;

// The camera path a course file stores for one stretch of road.
struct CameraPath {
    unsigned flags;
    float start, end;
    float speed;
    int pad10[2];
    int index;
    float depth[3];
    float minZoom, maxZoom;
    int pad30;
    CameraCurve *zoom;
    int pad38[2];
    CameraCurve *eye[3];
    int pad4c[3];
    CameraCurve *target[3];
};

struct ShotGrid {
    int count, pad04;
    CameraTarget **cars;
};

struct ShotRace {
    char pad00[24];
    ShotGrid *grid;
    char pad1c[28];
    RaceCourse *course;
    RaceBase *race;
    char pad40[28];
    int startDelay;
    char pad60[12];
    int resultOption;
    int skipping;

    int carCount() const { return grid->count; }
    CameraTarget *car(int index) const { return grid->cars[index]; }
};

struct ShotCurve {
    float cubic, quadratic, linear, duration;
    void configure(float start, float end, float frames);
    float evaluate(float t);
};

struct ShotState {
    short flags, phase;
    ShotRace *race;
    short first, second;
    char pad0c[10];
    short mode;
    CameraTarget *targets[2];
    char pad20[20];
    unsigned short changed;
    unsigned elapsed : 16;
    float distance, progress, position[3], previous[3], scale;
    char pad5c[20];
    int lap, savedIndex;
    char pad78[26];
    short tracking;
    char pad94[12];
    int previousMode;
    CameraTarget *previousTargets[2];
    char padac[20];
    ShotCurve curve;
    short remaining, duration;
};

float normalizeShotHeading(float angle);
float shotHeadingDelta(float angle, float reference);
extern "C" float courseCameraYaw(float x, float y, float z);
extern "C" float courseCameraPitch(float x, float y, float z);

extern "C" void shotTargetPosition(ShotState *shot, int index, float *x, float *y, float *z);

void resetShotState(ShotState *view, ShotRace *race, int index);
void beginShotTransition(ShotState *view, int car, int frames);
int initializeShotView(void *data, int car, int frames);

struct CourseCamera;
int inShotWindow(CourseCamera *camera, float distance, float from, float to);
CourseCamera *findNextLapCamera(ShotRace *race, const ShotState *shot, int *outLap);

#endif
