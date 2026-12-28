#ifndef CORE_RACE_CAR_PHYSICS_H
#define CORE_RACE_CAR_PHYSICS_H

#include "core/race/engine_params.h"
#include "core/race/transmission.h"
#include "core/race/race_course.h"
#include "core/system/video_mode.h"
#include "gt3/edition.h"
#include "gt3/edition_manifest.h"

class DynamicsConductor;
struct RaceLimits;
extern RaceLimits singlePlayerLimits;

enum {
    raceFramesPerSecond = VideoFrameRate,
    sharedBoostCap = GT3_SHARED_BOOST_CAP_PHYSICS,
    skipLowSpeedSteeringBalance = GT3_SHARED_BOOST_CAP_PHYSICS,
    skipDriverForceFeedback = GT3_SHARED_BOOST_CAP_PHYSICS
};
static const float contactSpeedLimit = GT3_CONTACT_SPEED_LIMIT;

/* The race clock counts 3000 ticks a second. */
enum { raceTicksPerFrame = 3000 / raceFramesPerSecond };

struct WheelState {
    float roadHeight;
    float previousHeight;
    float load;
    float steer;
    float camber;
    float lateralOffset;
    float travel;
    float travelSpeed;
    float rollingSpeed;
    unsigned char surface;
    unsigned char material;
    unsigned char surfaceFlags;
    unsigned char surfacePad;
    unsigned char needRepair;
    unsigned char repairPad;
    unsigned char speedForceEnabled;
    union { int repairState; float surfaceWear; };
    float surfaceScaleX;
    float surfaceScaleY;
    float wheelOffset;
    float offset[3];
    float gripLoadScale;
    float longitudinalSpeed;
    float lateralSpeed;
    float brakeForce;
    float wearGripFactor;
    unsigned char wearRateByte;
    signed char tireHeatLevel;
    unsigned char heatPad;
    unsigned char locked;
    float roadBump;
    float tireSlip;
    float slipInput;
    float bumpScale;
    float springForce;
    float dampingForce;
    float slipDirection;
    float slipFactor;
    float slipLateral;
    float slipLongitudinal;
    float driveForce;
    float sideForce;
    float brakeLevel;
    void addLevel(float amount);
    float wheelRotation;
    float wearScale;
    float oscillationVelocity;
    float tireWear;
};

struct TireForces {
    float resistance;
    float longitudinal;
    float lateral;
    float total;
    signed char driving;
    signed char reserved;
    signed char direction;
    signed char flags;
    float curve;
    float sinSteer, cosSteer;
    float slipAngle;
};

struct SuspensionParams {
    float bumpStop;
    float lowerLimit;
    float upperLimit;
    float restHeight;
    float referenceHeight;
    float springRate;
    float compression[3];
    float rebound[3];
    float antiRoll;
    float bumpRate;
    float unsprungMass;
    float preload;
    float bumpDamping;

    float damping(float speed);
};

struct SurfaceTableOptions {
    unsigned char bumpAmplitudeRaw[16];
    short density[16];
    unsigned char flags[3][16];
};

struct CarSetupOptions {
    unsigned char draftRangeRaw;
    unsigned char draftDragRaw;
    unsigned char draftDownforceRaw;
    unsigned char massAdd0;
    unsigned char massAdd1;
    unsigned char draftRiseRaw;
    unsigned char draftFallRaw;
    unsigned char axleScaleRaw;
    unsigned char powerLossCoeff;
    unsigned char reservedPowerLoss[2];
    unsigned char airDragCount;
    unsigned char airDragSpeed[8];
    unsigned char airDragValue[8];
    SurfaceTableOptions surface;
    unsigned char tireLoadRaw;
    unsigned char tireCoolingRaw;
    unsigned char tireSpeedOffsetKmh;
    unsigned char tireWearFloorPercent;
    unsigned char reservedWear[4];
    unsigned char slipSpeedLimit[2];
    unsigned char slipScaleEnable[2];
    unsigned char slipScaleMin[2];
    unsigned char slipScaleSpeed[2];
    unsigned char suspBias0;
    unsigned char suspBias1;
    unsigned char freshTireScale;
    unsigned char tireScale[3];
    unsigned char reservedTuning[10];
    unsigned char correctionReady;
    unsigned char reservedCorrection[3];
    unsigned char breakInDistance;
    unsigned char breakInLoss;
    unsigned char wearStart;
    unsigned char wearDistance;
    unsigned char wearLoss;
    unsigned char oilDistance;
    unsigned char newOilGain;
    unsigned char newOilDistance;
    unsigned char oilWarning;
    unsigned char reservedTail[19];
};
extern CarSetupOptions defaultCarOptions;

struct TireSurfaceParams {
    float loadGrip;
    float wearRate;
    float surfaceGrip[16];
    SplineTable lateralCurve;
    float lateralX[8], lateralY[9];
    SplineTable longitudinalCurve;
    float longitudinalX[6], longitudinalY[6];
    SplineTable resistanceCurve;
    float forceX[12], resistanceY[15];
    SplineTable gripCurve; /* samples the same forceX axis */
    float gripY[12];
    SplineTable lastCurve;
    float lastX[4], lastY[4];
};

struct DriveForceParams {
    float brakeRate;
    float brakeThreshold;
    float brakeCutScale;
    unsigned char flags[4];
    float throttleRate;
    float throttleThreshold;
    float throttleCutScale;
    unsigned char understeerFlags[4];
    float tractionGain;
    float tractionSlipSlope;
    float tractionSlipThreshold;
    float tractionGripScale;
    unsigned char oversteerBrakeActive;
    unsigned char oversteerCutActive;
    unsigned char understeerBrakeActive;
    unsigned char understeerCutActive;
};

struct CarParamsSub {
    float axlePos[2];
    float bodyWidth;
    float bodyHeight;
    float axleDistance[2];
    float wheelbase;
    float trackWidth;
    float rearWeight;
    float frontWeight;
    float halfTrack[2];
    unsigned char trackPad;
    unsigned char courseLineType;
    unsigned char courseLinePad;
    unsigned char hasAero;
    float lateralTransfer;
    float longitudinalTransfer;
    float bodyRestHeight;
    float wheelOffset[2];
    float mass;
    float invMass;
    float invSprungMass;
    float centerOfMassOffset;
    float maxSteerRad;
    struct SteerCurve {
        SplineTable table;
        float x[6];
        float y[6];
    } steerCurves[3];
    float steerRatio[2];
    float yawInertia;
    float invYawInertia;
    float pitchInertia[2];
    float rollInertia[2];
    float axleScale[2];
    EngineParams engine;
    TransmissionParams transmission;
    SuspensionParams suspension[2];
    SplineTable aeroTables[2];
    float aeroX[2][4];
    float aeroY[2][4];
    TireSurfaceParams tireSurfaces[6];
    unsigned char surfaceIndex[2][16];
    float rideHeight[2];
    float topSpeed;
    float camber[2];
    float camberGain[2];
    float camberCurve[2];
    float armLength[2];
    float casterFactor;
    float toe[2];
    float brakeTorque[2];
    float handBrakeTorque;
    float aeroScale;
    float downforceScale[2];
    float downforceOffset[2];
    float downforceRatio[2];
    float dragBase;
    float axleWeight[2];
    float speedForceScale;
    float dragCoeff;
    float downforceDrag[2];
    float suspBias[2];
    float suspScale[2];
    DriveForceParams driveForces;

    int configure(CarEngineSpec *spec, int option, void *ctx, RaceLimits *limits,
                  EngineCondition *condition);
    void estimateTopSpeed(EngineCondition *condition);
    void initTopSpeed(EngineCondition *condition, void *ctx);
    TireSurfaceParams *tireSurface(int wheel, int surface);
    float wheelX(int wheel, float steer, float travel);
    float wheelToe(int wheel, float steer, float travel);
    float wheelCamber(int wheel, float steer, float travel);
    void selectMeterScale(int *unit, int *speed, int *shift, int *rpm);
};

enum { pitchAxis, rollAxis, headingAxis };

struct CarStateSub {
    float position[3];
    float axes[3][3];
    float groundPosition[3];
    float groundAxes[3][3];
    WheelState wheels[4];
    TireForces orientation[4];
    signed char shiftInput[4]; /* what the driver asks of the gearbox */
    float axleTorque[2];
    float shiftStartEngineSpeed;
    float shiftTargetEngineSpeed;
    float invEffectiveMass;
    float airDrag;
    float understeerAmount;
    float oversteerAmount;
    float travelScale;
    unsigned char travelStateTail[12];
    float suspensionTravel[4];
    float suspensionForce[4];
    unsigned char suspensionStateTail[16];
    float progress;
    unsigned char carIndex;
    signed char driverKind;
    unsigned char isAiEntry;
    int courseHint;
    float distance;
    float odometerRemainder;
    EngineCondition condition;
    float clutchEngagement;
    float steerAngle;
    float steerForceScale;
    float steerVelocity;
    float f_428;
    float f_42c;
    float handBrakeInput;
    short f_434;
    unsigned char f_436;
    unsigned char clutchState;
    unsigned char axleFlag[2];
    unsigned char shiftDelayFrames;
    unsigned char revCut;
    float prevTurboThrottle;
    float turboThrottle;
    short turboRpmPrimary;
    short turboRpmSecondary;
    float engineSpeed;
    float velocity[3];
    float axleSpeed[2];
    unsigned char centerDiffFlag;
    unsigned char transmissionMode;
    unsigned short manualShiftHoldFrames;
    unsigned char shiftDemandLevel;
    unsigned char shiftDemandCooldown;
    unsigned char shiftDemandTimer;
    unsigned char lapAdjustment;
    float angles[3]; /* indexed by attitude axis */
    float lateralGripLoad;
    float yawAcceleration;
    float yawRate;
    float rollRate;
    float pitchRate;
    float vx;
    float vy;
    short engineRpm;
    unsigned char sectorIndex;
    unsigned char markerIndex;
    float groundAngles[2]; /* pitch and roll of the road under the car */
    float steerSlipRatio;
    float inverseStep;
    float appliedThrottle;
    float minSteerAngle;
    float maxSteerAngle;
    float driveTorque;
    float dragTorque;
    float aeroDrag;
    float aeroDownforce[2];
    float longitudinalAccel;
    float f_4c8;
    float f_4cc;
    float roadDragForce;
    float lateralDragForce;
    float longitudinalForce;
    unsigned char stationaryHold;
    unsigned char bottomedWheelMask;
    signed char pitBoxId;
    unsigned char offTrackFrames;
    unsigned char isFinished;
    unsigned char racePosition;
    short peakTurboRpm;
    unsigned char chassisMotionLevel;
    unsigned char engineLoadLevel;
    unsigned char turboWhineLevel;
    unsigned char blowoffActive;
    float blowoffLevel;
    float boostGauge;
    float curbRumbleBase;
    float absDriveTorque;
    float headingOffset, pitchOffset; /* body attitude relative to the smoothed one */
    struct {
        float position, velocity, acceleration;
    } headingFilter;
    struct {
        float position, velocity;
    } pitchFilter;
    float filteredSteerForce;
    int steerForceHoldFrames;
    unsigned char pitMessage;
    unsigned char pitMessageTimer;
    unsigned char lapInvalidFlags;
    unsigned char aiAccelerating;
    unsigned char asmAssistState;
    unsigned char tcsAssistState;
    unsigned char fullThrottleHold;
    signed char f_523;
    float timeScale;
    float draftInput;
    float draftLevel;
    unsigned int lapStartTime;
    unsigned char pitState;
    unsigned char pitFlags;
    unsigned short pitTimer;

    float applySpring(WheelState *wheel, SuspensionParams *axle, int index, float travel);
    void measureTravel(CarParamsSub *params, float scale);
    int travelMask(CarParamsSub *params, int mask);
    void resetFilters();
    int adjustedLap() const;
    int lift(float distance);
    void setMode(int flag);
    void resetContact();
};

struct CarTailSub {
    unsigned char rumbleSmall;
    unsigned char rumbleLarge;
    unsigned char forceFeedback;
};

struct DriverLineTuning {
    float initial;
    float speed;
    float speedBias;
    float steerRate;
    float excessThrottleScale;
    float excessBrakeScale;
    float invSpeedScale;
    float lookAheadNear;
    float lookAheadFar;
    DriveForceParams drive;
    float frontGripBias;
    float sustainedCurveBoost;
    float steerStepRate;
    float pitLaneSpeed;
    int sustainedCurveFrames;
    float weight;
};

struct PitLane;

struct CarControl {
    DynamicsConductor *conductor;
    CarPhysics *car;
    PitLane *lane;
    DriverLineTuning tuning;
    unsigned char tuningTail[4];
    unsigned char mode;
    unsigned char modeStateTail[0x8c - 0x81];
    float previousSpeed;
    float lineSpeed;
    unsigned char speedStateTail[0xbc - 0x94];

    int select(int mode, int flag);
};

struct CarSavedPose {
    float interpolatedPos[3];
    float interpolatedGroundPos[3];
    float brakeFactor;
    float prevPos[3];
    float prevGroundPos[3];
    float angles[3];
    float groundAngles[2];
    float wheelTravel[4];
    float wheelSteer[4];
    float wheelCamber[4];
    float wheelLateralOffset[4];
    float wheelOffset[4];
    float wheelRotation[4];
    float contactScale0[4];
    float contactScale1[4];
    float contactPos[4][3];
    float wheelWearScale[4];
    float prevBrakeFactor;
    float headingOffset;
    float pitchOffset;
    float progress;
};

/* Whether the car runs a fitted gearbox instead of the stock one. */
struct GearboxState {
    unsigned char fitted;
    unsigned char initialized;

    GearboxState() : fitted(0), initialized(0) {}
};

class CarPhysics {
public:
    unsigned int raceSession;
    DynamicsConductor *conductor;
    RaceCourse *course;
    unsigned int drivingRecord;
    CarParamsSub params;
    float distanceScale;
    float timeOffset;
    CarControl control;
    CarStateSub state;
    CourseContact contacts[4];
    CarSavedPose savedPose;
    short steerInputCurrent;
    short steerInputPrevious;
    float speed;
    float maxSpeed;
    unsigned char telemetryTail[0x14];
    unsigned int bestTime;
    float contactVibration;
    signed char contactType;
    signed char contactEdge;
    short countdown;
    GearboxState gearbox;
    unsigned char gearboxPad[2];
    CarTailSub tail;
    float meterSpeed;

    void selectMeterScale(int *unit, int *speed, int *shift, int *rpm);
    void groundOrientation();
    void wheelVelocities();
    void projectVelocity();
    void updateWheelSpeed();
    void smoothSpeed();
    int oilWarning();
    void setWheelLevels(float level);
    void setLevel(float level);
    int normalMode() const;
    void clearBestTime();
    int improveTime(unsigned int time);
    void setCondition(const EngineCondition *condition);
    void advanceDistance();
#if GT3_CONVERTED_UNITS
    float displayDistance();
#endif
    void updateSpeed();
    float throttleTorque(float throttle);
    void sampleRoad();
    void scaleSurface0Or7To9(int wheel, float x, float y, float *outX, float *outY);
    void scaleSurface6Or12Or14(int wheel, float x, float y, float *outX, float *outY);
    void scaleSurface5(int wheel, float x, float y, float *outX, float *outY);
    void scaleSurface1Or13(int wheel, float x, float y, float *outX, float *outY);
    void scaleSurface2To4(int wheel, float x, float y, float *outX, float *outY);
    void steerWheels();
    void updateTravel();
    void updateSuspension();
    void wheelForces(float *total, float *moment);
    void clearFrameFlags();
    void setValue(float value);
    void recordSpeed(float speed);
    void resetState();
    void tickPitMessage();
    void setPitMessage(int state);
    int leavePit();
    int preparePit();
    int enterPit();
    int approachPitBox();
    int exitPitBox();
    int setPitState5();
    int setPitState6();
    int isPlayer();
    void setMode(int mode);
    int inPitLane();
    void updatePitState(float curV, float prevV);
    CarPhysics() {}
};

// North America and Europe delay shifting briefly after grid/pit start.
enum { hasStartShiftDelay = GT3_EXTENDED_PHYSICS };

struct CarGridEntry {
    unsigned char entryHeader[24];
    CarPhysics *car;
};

struct CarGridList {
    int count, capacity;
    CarGridEntry **entries;
};

struct CarGridContext {
    unsigned char contextHeader[24];
    CarGridList *grid;
};

#endif
