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
    int speedTail[2];
    int index;
    float depth[3];
    float minZoom, maxZoom;
    int zoomHeader;
    CameraCurve *zoom;
    int eyeHeader[2];
    CameraCurve *eye[3];
    int targetHeader[3];
    CameraCurve *target[3];
};

struct ShotGrid {
    int count, capacity;
    CameraTarget **cars;
};

struct ShotRace {
    char orgHeader[24];
    ShotGrid *grid;
    char eventHeader[28];
    RaceCourse *course;
    RaceBase *race;
    char raceLinks[28];
    int startDelay;
    char delayTail[12];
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
    char slotHeader[10];
    short mode;
    CameraTarget *targets[2];
    char targetState[20];
    unsigned short changed;
    unsigned elapsed : 16;
    float distance, progress, position[3], previous[3], scale;
    char motionTail[20];
    int lap, savedIndex;
    char lapTail[26];
    short tracking;
    char trackingTail[12];
    int previousMode;
    CameraTarget *previousTargets[2];
    char previousTail[20];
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
