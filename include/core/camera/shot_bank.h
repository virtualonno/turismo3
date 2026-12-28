#ifndef CORE_CAMERA_SHOT_BANK_H
#define CORE_CAMERA_SHOT_BANK_H

#ifdef __GNUG__
#pragma interface
#endif

#include "core/camera/return_spring.h"
#include "core/camera/rotation_damper.h"
#include "core/camera/shot_state.h"
#include "core/race/race_course.h"

struct CameraShot {
    enum { Steady = 4 };

    float x, y, z;
    float pitch, angle, roll;
    float zoom;
    int flags;
    char rest[32];
};

struct CameraShotList {
    char prefix[104];
    int count;
    CameraShot *shots;
};

struct CameraScene {
    int header;
    CameraShotList *list;
};

struct Control;
struct MapCar;

struct CameraSequence {
    char prefix[20];
    int index;
    MapCar *car;
    char carState[4600 - 28];
    CameraScene *scene;
};

struct CameraSelector {
    char prefix[348];
    CameraSequence *sequence;
    void select(int);
    void selectPair(int value);
    int carMask(int index);
    int choices(int car, int *out, int size, int mask, int type);
    int pairChoices(ShotRace *race, int index, int *out, int size, int mask, int type);
};

// The race's cue source (RaceBGMBase) supplies both time to the next cue and its trigger.
struct CameraCueSource {
    void *organization;
    virtual void release() = 0;
    virtual void update() = 0;
    virtual float timeToCue(int cue) = 0;
    virtual int triggered(int cue) = 0;
};

extern "C" char *getRaceEntryLabel(char *owner);
int cameraBlendReady(int mode, float weight);

struct ShotVector {
    float x, y, z, w;
} __attribute__((aligned(16)));

struct ShotDispatch {
    virtual ~ShotDispatch();
    virtual void prepare();
    virtual void update();
    virtual float transformX();
    virtual float transformY();
    virtual float transformZ();
    virtual void applyView();
    virtual void applyProjection();
    virtual void configure(void *);
    virtual int mode();
    virtual void applyLens();
    virtual void setViewport(float *);
    virtual void advance();
    virtual int selectedIndex();
    virtual void refresh();
    virtual int changeReason(ShotRace *race, int preset);
    virtual int outside(ShotRace *race, ShotState *state);
    virtual int activate();
    virtual int inTransition();
    virtual int finished();
    virtual int status();
};

struct ShotView : ShotDispatch {
    unsigned char header[60];
    float transform[16];
    float lens, previousLens, zoom, previousZoom;
    ShotVector vectors[4];
    float scale, previousScale;
    int tracking, frame, previousFrame;
    float roll;
    int phase, phaseFrames, holdFrames;
    RaceCourse *course;
    unsigned char reserved[8];
};

// Places itself beside the course for the seconds it will be shown.
struct CourseShotView : ShotView {
    virtual float weight();
    virtual int resolvedMode();
    virtual void start(ShotState *state, RaceCourse *course, float seconds);
};

// Needs only the seconds it will be shown.
struct TimedShotView : ShotView {
    virtual float weight();
    virtual int resolvedMode();
    virtual void start(ShotState *state, float seconds);
};

// Needs only the course it is shown on.
struct FollowShotView : ShotView {
    virtual float weight();
    virtual int resolvedMode();
    virtual void start(ShotState *state, RaceCourse *course);
};

// Shown for some seconds, or for a lap of one car.
struct LapShotView : ShotView {
    virtual float weight();
    virtual int resolvedMode();
    virtual void start(ShotState *state, float seconds);
    virtual void startLap(ShotState *state, int lap, int car);
};

struct DesignerSample {
    float position, velocity, target, rate, scale;
};

// Follows the camera path that a course file stores for each stretch of road.
struct DesignerCamera : ShotView {
    unsigned char onboardState[384 - 256];
    CourseCamera *shot;
    int shotHeader;
    RotationDamperState yawDamper;
    RotationDamperState pitchDamper;
    unsigned char damperState[16];
    unsigned seed;
    unsigned char springState[28];
    short zooming, leaning;
    float zoomScale, leanSpeed, leanOffset;
    ReturnSpring spring;
    int lap;
    unsigned char sampleHeader[24];
    DesignerSample samples[128];
    unsigned char sampleTail[52];

    virtual float weight();
    virtual int resolvedMode();
    virtual void updateShot(int car, int frame, int flags);
    virtual void start(ShotState *state, int lap, RaceCourse *course, CourseCamera *shot, int index);
};

struct ShotChannel {
    unsigned char header[416];
    ShotState selection;
    unsigned char battleFocus[308 - sizeof(ShotState)];
    ShotView *view;
    unsigned char viewTail[768 - 728];
    ShotView onboard;
    unsigned char onboardParams[260 - sizeof(ShotView)];
    float onboardAngle;
    unsigned char onboardTail[384 - 264];
    DesignerCamera designer;
    FollowShotView first;
    unsigned char firstTail[320 - sizeof(ShotView)];
    FollowShotView second;
    unsigned char secondTail[320 - sizeof(ShotView)];
    CourseShotView automatic;
    unsigned char automaticTail[320 - sizeof(ShotView)];
    TimedShotView roadside;
    unsigned char roadsideTail[384 - sizeof(ShotView)];
    ShotView third;
    unsigned char tail[320 - sizeof(ShotView)];
    TimedShotView matrix;
    unsigned char matrixTail[384 - sizeof(ShotView)];
    TimedShotView orbit;
    unsigned char orbitTail[384 - sizeof(ShotView)];
    LapShotView logger;
    unsigned char loggerTail[448 - sizeof(ShotView)];
    int state;
    unsigned char stateTail[60];
};

struct ShotBounds {
    unsigned char sceneLights[2432];
    float x, y, z, gradeParams[2], radius;
};

struct ShotRange {
    enum View { CourseView, OnboardView, ThirdView, ViewCount };

    unsigned view;
    short first, last;
    unsigned shown() const { return view; }
    int start() const { return first; }
    int end() const { return last; }
};

struct ViewLayout {
    int horizontal;
    unsigned column;
    int vertical;
    unsigned row;
    unsigned flags;
};

struct ShotBank {
    enum {
        EyeMask = 3, SplitX = 4, SplitY = 8,
        LayoutMask = 0xf0, RotateViews = 0x10, NarrowAngle = 0x100
    };

    // Course camera requests: look for another shot, or restart the present one for a new target.
    enum { ReplaceShot = 1, TargetChanged = 2, FollowShot = 4 };

    // Whether a view change asks for a blend, whose strength is in blend.
    enum BlendMode { NoBlend, BlendViews };

    void *dispatch;
    float viewport[7];
    float origin[2];
    unsigned char header[532];
    int overrideOrigin;
    float customOrigin[2];
    int overrideBounds;
    float customBounds[4];
    int projectionActive;
    float projectionLevel;
    int projectionFading;
    BlendMode mode;
    float blend;
    int pending;
    int requestedCar;
    unsigned char viewState[136];
    ShotChannel channels[4];
    int frameCounter;
    short controlled[4];
    int cueFrame;
    unsigned demoActive : 8;
    int demoFrame, demoCamera;
    unsigned seed;
    int cue;
    float cueTime;
    signed char alternate, reverse, useFirst, alternatePhase, useSecond;
    signed char changeTarget, nextTarget;
    float effectsLevel, weight;
    int countdown;
    char grooveMeter[0x96d8 - 0x963c];
    int current, previous;
    ShotRange ranges[4];
    unsigned primary, secondary, front, rear;
    unsigned flags;
    float viewWeight;

    void reset(ShotRace *race, int car);
    int startCourseDemo(ShotRace *race);
    void advanceCourseDemo(ShotRace *race);
    int needsViewChange(int index, ShotRace *race, int cueOnly);
    int selectCourseCamera(int index, ShotRace *race, Control *control, int flags);
    int updateMusicShot(ShotRace *race, int, Control *control, int index);
    void updateCueTime(ShotRace *race);
    void updateCues(ShotRace *race);
    int needsIndexChange(ShotRace *race, int index);
    int needsTargetChange(ShotRace *race, CameraTarget *target);
    int viewGroup();
    void applyViewOffset();
    int selectOnboard(int index, int, int, int configure);
    void setLayout(const ViewLayout *layout);
    void computeViewport();
    void fullWidthViewport();
    int primaryRear();
    int secondaryRear();
    int primaryFront();
    int secondaryFront();
    void setPrevious(int index);
    void setCurrent(int index);
    int viewMode();
    int viewStatus();
    void transformZ();
    void transformY();
    void transformX();
    float lens();
    void applyLens();
    void setViewport();
    void refresh();
    float scale();
    float getWeight();
    void setWeight(float value);
    void setState(int index, int value);
    int hasOverride();
    void requestUpdate();
    int rangeEnd(int index);
    int rangeStart(int index);
    void setView(int index, ShotView *view);
    ShotChannel *channel(int index);
    void bounds(const ShotBounds *source, float *out);
    int targets(int target);
    int selectSecond(int index);
    int selectFirst(int index);
    int selectThird(int index);
    ShotChannel *active();
    float vectorZ(int index);
    float vectorY(int index);
    float vectorX(int index);
};

#endif
