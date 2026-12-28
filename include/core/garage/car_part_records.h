#ifndef CORE_GARAGE_CAR_PART_RECORDS_H
#define CORE_GARAGE_CAR_PART_RECORDS_H

/* Tables of the car parameter database, by the index its lookups take. */
enum CarPartTable {
    PART_TABLE_BRAKE = 0,
    PART_TABLE_BRAKE_CONTROLLER = 1,
    PART_TABLE_STEERING = 2,
    PART_TABLE_CHASSIS = 3,
    PART_TABLE_LIGHT_WEIGHT = 4,
    PART_TABLE_AERO = 5,
    PART_TABLE_ENGINE = 6,
    PART_TABLE_PORT_POLISH = 7,
    PART_TABLE_ENGINE_BALANCE = 8,
    PART_TABLE_DISPLACEMENT = 9,
    PART_TABLE_COMPUTER = 10,
    PART_TABLE_NA_TUNE = 11,
    PART_TABLE_TURBINE = 12,
    PART_TABLE_CENTER_DIFF = 13,
    PART_TABLE_FLYWHEEL = 14,
    PART_TABLE_CLUTCH = 15,
    PART_TABLE_PROPELLER_SHAFT = 16,
    PART_TABLE_GEARBOX = 17,
    PART_TABLE_SUSPENSION = 18,
    PART_TABLE_INTERCOOLER = 19,
    PART_TABLE_MUFFLER = 20,
    PART_TABLE_LSD = 21,
    PART_TABLE_TRACTION_CONTROL = 22,
    PART_TABLE_STABILITY_CONTROL = 23,
    PART_TABLE_WHEEL = 24, // Its effect on the physics is an empty routine.
    PART_TABLE_TIRE_SIZE = 25,
    PART_TABLE_TIRE_SURFACE = 26,
    PART_TABLE_TIRE_COMPOUND = 27,
    PART_TABLE_FRONT_TIRE = 28,
    PART_TABLE_REAR_TIRE = 29,
    PART_TABLE_CAR = 30, // The car itself, by its own key.
    PART_TABLE_OPPONENT = 31, // The cars that a race enters against the player.
    PART_TABLE_RACE = 32,
    PART_TABLE_COURSE = 34, // What the symbol names call the category of a race.
    PART_TABLE_PRESET = 35 // Cars that come with parts and settings of their own.
};

/* Indices into EntryCarSpec::keys, the parts that a car carries. */
enum CarPartKey {
    PART_KEY_BRAKE = 0,
    PART_KEY_BRAKE_CONTROLLER = 1,
    PART_KEY_CHASSIS = 2,
    PART_KEY_ENGINE = 3,
    PART_KEY_CENTER_DIFF = 4,
    PART_KEY_GEARBOX = 5,
    PART_KEY_SUSPENSION = 6,
    PART_KEY_LSD = 7,
    PART_KEY_FRONT_TIRE = 8,
    PART_KEY_REAR_TIRE = 9,
    PART_KEY_STEERING = 10,
    PART_KEY_LIGHT_WEIGHT = 11,
    PART_KEY_AERO = 12,
    PART_KEY_PORT_POLISH = 13,
    PART_KEY_ENGINE_BALANCE = 14,
    PART_KEY_DISPLACEMENT = 15,
    PART_KEY_COMPUTER = 16,
    PART_KEY_NA_TUNE = 17,
    PART_KEY_TURBINE = 18,
    PART_KEY_FLYWHEEL = 19,
    PART_KEY_CLUTCH = 20,
    PART_KEY_PROPELLER_SHAFT = 21,
    PART_KEY_MUFFLER = 22,
    PART_KEY_INTERCOOLER = 23,
    PART_KEY_STABILITY_CONTROL = 24,
    PART_KEY_TRACTION_CONTROL = 25,
    PART_KEY_WHEEL = 26 // Zero for the wheels the car came with.
};

/* Indices into EntryCarSpec::settings for the values these parts let a player adjust. */
enum CarSetting {
    SETTING_GEAR_RATIOS = 0, // Eight ratios.
    SETTING_FINAL_DRIVE = 8,
    SETTING_TOP_SPEED = 9,
    SETTING_CENTER_DIFF = 10,
    SETTING_BRAKE_FRONT = 11,
    SETTING_BRAKE_REAR = 12,
    SETTING_DOWNFORCE_FRONT = 13,
    SETTING_DOWNFORCE_REAR = 14,
    SETTING_BOOST_0 = 15,
    SETTING_BOOST_RPM_0 = 16,
    SETTING_BOOST_RESPONSE_0 = 17,
    SETTING_BOOST_1 = 18,
    SETTING_BOOST_RPM_1 = 19,
    SETTING_BOOST_RESPONSE_1 = 20,
    SETTING_CAMBER_FRONT = 21,
    SETTING_CAMBER_REAR = 22,
    SETTING_HEIGHT_FRONT = 23,
    SETTING_HEIGHT_REAR = 24,
    SETTING_TOE_FRONT = 25,
    SETTING_TOE_REAR = 26,
    SETTING_SPRING_RATE_FRONT = 27,
    SETTING_SPRING_RATE_REAR = 28,
    SETTING_SPRING_PERCENT_FRONT = 29,
    SETTING_SPRING_PERCENT_REAR = 30,
    SETTING_BOUND_FRONT_0 = 31,
    SETTING_BOUND_FRONT_1 = 32,
    SETTING_REBOUND_FRONT_0 = 33,
    SETTING_REBOUND_FRONT_1 = 34,
    SETTING_BOUND_REAR_0 = 35,
    SETTING_BOUND_REAR_1 = 36,
    SETTING_REBOUND_REAR_0 = 37,
    SETTING_REBOUND_REAR_1 = 38,
    SETTING_STABILIZER_FRONT = 39,
    SETTING_STABILIZER_REAR = 40,
    SETTING_LSD_INITIAL_FRONT = 41,
    SETTING_LSD_INITIAL_REAR = 42,
    SETTING_LSD_ACCEL_FRONT = 43,
    SETTING_LSD_ACCEL_REAR = 44,
    SETTING_LSD_DECEL_FRONT = 45,
    SETTING_LSD_DECEL_REAR = 46,
    SETTING_DEFAULT_FINAL_DRIVE = 47, // As the gearbox came. The gear limits start from it.
    SETTING_TRACTION_CONTROL = 48,
    SETTING_TORQUE_SCALE = 50, // Zero keeps the scale of the fitted parts.
    SETTING_STABILITY_0 = 51, // The only stability level the tuning menu offers.
    SETTING_STABILITY_1 = 52,
    SETTING_STABILITY_2 = 53,
    SETTING_STABILITY_3 = 54
};

/* Every car-specific part record begins with its own key and the car it fits. */
struct CarPartHeader {
    unsigned long key, carKey;
};

/* What every part record begins with: its own key, the car it fits and its upgrade stage. */
struct CarPartRecord : CarPartHeader {
    unsigned char stage;
};

struct BrakeControllerRecord : CarPartHeader {
    unsigned char stage;
    unsigned char frontLevels, frontMin, frontMax, defaultLevel;
    unsigned char rearLevels, rearMin, rearMax;
    int pad_0x18;
    int price;
};

struct AeroRecord : CarPartHeader {
    unsigned char stage;
    unsigned char frontMin, frontMax, frontDefault;
    int price;
    unsigned long modelKey; // The car whose model is drawn with this part.
    float frontAxleMm, rearAxleMm, bodyWidthMm, bodyHeightMm;
    unsigned short massPermille, trackMm[2], widthMm;
    unsigned char inertiaPercent, dragPercent;
    unsigned char rearMin, rearMax, rearDefault;
    unsigned char wheelOffset[2], camber[2];
    float dragArea;
};

struct CenterDiffRecord : CarPartHeader {
    unsigned char stage;
    unsigned char minimum, maximum, defaultValue;
    unsigned char driveLayout, centerDiff;
    unsigned short flywheelRaw, wheelInertiaRaw[2], wheelMassRaw[2], flywheelInertiaRaw;
    int price;
};

struct PropellerShaftRecord : CarPartHeader {
    unsigned char stage;
    unsigned char flywheelPercent, wheelInertiaPercent[2], wheelMassPercent[2];
    int pad_0x18;
    int price;
};

/* Mufflers, intercoolers, port polishing, displacement and computer parts all scale the
   torque curve at its start and end. */
struct TorqueScaleRecord : CarPartHeader {
    unsigned char stage;
    unsigned char endPercent, startPercent;
    int price;
};

/* Four adjustable stability channels (brake rate, brake cut, throttle rate, throttle cut).
   Each has two enable bits, packed into the spec's drive flags. */
struct StabilityControlRecord : CarPartHeader {
    unsigned char stage;
    unsigned char brakeRateLevels, brakeRateDefault, brakeThreshold, brakeRateMin, brakeRateMax;
    unsigned char brakeCutEnable, brakeRateEnable;
    unsigned char brakeCutLevels, brakeCutMin, brakeCutMax, brakeCutDefault;
    unsigned char throttleCutEnable, throttleRateEnable;
    unsigned char throttleRateLevels, throttleRateMin, throttleRateMax, throttleRateDefault, throttleThreshold;
    unsigned char throttleCutLevels, throttleCutMin, throttleCutMax, throttleCutDefault;
    int pad_0x28;
    int price;
};

struct TractionControlRecord : CarPartHeader {
    unsigned char stage;
    unsigned char defaultLevel, levels, gain, slipSlope, minimum, maximum, slipThreshold;
};

struct BrakeRecord : CarPartHeader {
    unsigned char stage;
    unsigned char torqueRaw[2], handTorqueRaw;
    int price;
};

struct CurvePoints {
    unsigned char x[6], y[6];
};

struct SteeringRecord : CarPartHeader {
    unsigned char stage;
    unsigned char maxSteerDeg;
    CurvePoints rearTire, steer, frontTire;
};

struct ChassisRecord : CarPartHeader {
    unsigned char frontWeightPercent, pad_0x11;
    unsigned char frontGripRaw, pad_0x13; // Grip is stored less 124.
    unsigned short lengthMm, heightMm, wheelBaseMm, massKg;
    unsigned char yawInertiaHundreds, gravityHeightRaw, rearGripRaw;
};

struct LightWeightRecord : CarPartHeader {
    unsigned char stage;
    unsigned char inertiaPercent;
    unsigned short massPermille;
    int price;
};

struct EngineRecord : CarPartHeader {
    unsigned char pad_0x10[4];
    unsigned short aspirationName, soundNumber; // The number is that of its sound banks.
    unsigned short torqueRaw[16];
    // Peak figures, and the strings that name the displacement and the peak engine speeds.
    unsigned short displacementLabel, power, powerRpmLabel, torque, torqueRpmLabel;
    unsigned char baseScaleTenths, shiftMarginTens, idleRpmTens, redlineHundreds, shiftRpmHundreds;
    unsigned char rpmPoints[16], numPoints;
};

/* Engine balancing and naturally aspirated tuning also move the torque curve up the revs. */
struct EngineTuneRecord : CarPartHeader {
    unsigned char stage;
    unsigned char curveRpmHundreds, redlineHundreds, endPercent, startPercent;
    int pad_0x18;
    int price;
};

struct TurbineStage {
    unsigned char boost, rpm, response;
};

struct TurbineRecord : CarPartHeader {
    unsigned char stage;
    unsigned char boostLimitTenths;
    TurbineStage stages[2];
    unsigned char redlineHundreds, shiftRpmHundreds, pad_0x1a, startPercent;
    unsigned short endPercent;
    int pad_0x20;
    int price;
};

/* Flywheels and clutches share the same inertia-scaling layout; clutches also supply
   the engagement byte copied to CarEngineSpec::padCC. */
struct ClutchRecord : CarPartHeader {
    unsigned char stage;
    unsigned char flywheelPercent, flywheelInertiaPercent, wheelInertiaPercent[2];
    unsigned char engagementByte; // copied to CarEngineSpec::padCC; physics role unconfirmed
    int pad_0x18;
    int price;
};

typedef ClutchRecord FlywheelRecord;

struct TransmissionRecord : CarPartHeader {
    unsigned char stage;
    unsigned char gearCount;
    unsigned short ratios[8];
    unsigned short defaultFinalDrive, maxFinalDrive, minFinalDrive;
    unsigned char ratiosFollowSpeed; // The top speed setting then decides the ratios.
    unsigned char defaultTopSpeed, minTopSpeed, maxTopSpeed;
    int price;
};

struct SettingRange {
    unsigned char minimum, maximum, defaultValue;
};

struct HeightRange {
    unsigned short minimum, maximum, defaultValue;
};

/* Two damper rates share one number of levels. */
struct DamperRange {
    unsigned char levels;
    SettingRange rates[2];
};

struct StabilizerRange {
    unsigned char levels;
    SettingRange level;
};

/* Arrays of two hold the front axle first. */
struct SuspensionRecord : CarPartHeader {
    unsigned char stage;
    SettingRange camber[2], toe[2];
    unsigned char height[2], bumpHeight[2];
    SettingRange springRate[2];
    unsigned char springPercent[2];
    unsigned char bumpRate[2];
    DamperRange boundFront, reboundFront, boundRear, reboundRear;
    StabilizerRange stabilizer[2];
    unsigned char pad_0x4f;
    HeightRange heightLimit[2];
    unsigned char unsprungMass[2];
    unsigned char toeAngle[2];
    unsigned char aeroAngleFront[4], aeroForceFront[4], aeroAngleRear[4], aeroForceRear[4];
    unsigned char damperRateFront[4], damperRateRear[4];
    unsigned char droopMm[2], bumpDamping[2];
    int price;
};

struct LsdRange {
    unsigned char defaultValue, minimum, maximum;
};

struct LsdAxle {
    unsigned char code;
    LsdRange initial, accel, decel;
};

struct LsdRecord : CarPartHeader {
    unsigned char stage;
    LsdAxle axles[2];
    int pad_0x28;
    int price;
};

/* The compound and surface grip of a tire on each of three kinds of road. */
struct TireRecord : CarPartHeader {
    unsigned char stage;
    int price;
    unsigned long sizeKey;
    unsigned long compoundKeys[4], surfaceKeys[4];
};

struct TireSizeRecord {
    unsigned long key;
    unsigned char rimInches, aspectStep, widthStep;
};

struct TireSurfaceRecord {
    unsigned long key;
    unsigned char percent[13];
};

struct TireCompoundRecord {
    unsigned long key;
    unsigned char gripPercent, maxAngleDeg;
    unsigned char loadX[4], loadY[4];
    unsigned char lateralX[8], lateralY[8];
    unsigned char brakeX[6], brakeY0[6], brakeY1[6];
    unsigned char driveX[6], driveY0[6], driveY1[6];
    unsigned char slipX[6], slipY[6];
    unsigned char scalePercent;
};

/* Wheels fit every car, so their record names none. */
struct WheelRecord {
    unsigned long key;
    int price;
    unsigned short name;
};

/* The parts of a whole car, in the order of the database and not of EntryCarSpec::keys. */
struct CarPartKeys {
    unsigned long brake, brakeController, steering, chassis, lightWeight, aero, engine;
    unsigned long portPolish, engineBalance, displacement, computer, naTune, turbine;
    unsigned long centerDiff, flywheel, clutch, propellerShaft, lsd, gearbox, suspension;
    unsigned long intercooler, muffler, frontTire, rearTire;
    unsigned long stabilityControl, tractionControl, wheel;
};

/* The names, prices and sale flags of a whole car. Names are string table indices; the store
   that counts credits in hundreds and the European languages have their own. */
struct CarCatalogRecord {
    unsigned long key;
    CarPartKeys parts;
    unsigned short makerLogo, tunerLogo;
    unsigned short modelName, specLabel;
    unsigned short resourceName; // What the car's pictures are filed under.
    int price;
    unsigned char flags, mode;
    unsigned short hundredfoldModelName, hundredfoldSpecLabel;
    unsigned char rawF6, hiddenRegions;
    int rawF8, rawFC;
    unsigned short languageModelName, languageSpecLabel, maker;
};

/* A car with parts and settings of its own. Each axle has its own differential. */
struct CarPresetRecord {
    unsigned long key;
    unsigned long carKey;
    CarPartKeys parts;
    struct {
        unsigned char initial, accel, decel;
    } lsd[2];
    unsigned char topSpeed, pad_0xef;
    unsigned char dampers[8]; // From SETTING_BOUND_FRONT_0 on.
    unsigned char downforce[2], camber[2], toe[2], stabilizer[2];
    unsigned short height[2], springRate[2];
    unsigned char tractionControl, stability;
    unsigned short torqueScale, finalDrive;
};

#endif
