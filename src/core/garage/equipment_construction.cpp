#ifdef __GNUG__
#pragma implementation "equipment_construction_deferred.h"
#endif
#include "core/garage/car_color_database.h"
#include "core/garage/car_information_flags.h"
#include "core/garage/car_part_records.h"
#include "core/garage/database_io.h"
#include "core/garage/equipment_records.h"
#include "core/garage/parameter_database.h"
#include "core/garage/setting_archive.h"
#include "core/race/engine_params.h"
#include "core/race/player_equipment_view.h"
#include "core/race/race_entry.h"
#include "core/race/race_units.h"
#include "core/system/virtual_slot.h"
#include "gt3/compiler.h"
#include "gt3/edition.h"
#include "gt3/edition_bindings.h"
#include <string.h>
#include "core/system/rtti_runtime.h"

static inline void copyBytes(void *dst, const void *src, unsigned int size) {
    void *(*copy)(void *, const void *, unsigned int) = memcpy;
    copy(dst, src, size);
}

struct EntryParts : EntryCarSpec {};
struct EquipmentRecords;

struct EntryOptions {
    unsigned long id;
    unsigned char colorData[16];
    unsigned long keys[27];
    unsigned char tuning[224];
    void *tables;
    const char *names;
    const char *descriptions;
};

/* TireSurfaceSpec as the tire solver's setup reads it: counted curves, then a percentage of
   the grip for each of sixteen road surfaces. */
struct TireSurfaceTables {
    unsigned char gripPercent, maxAngleDeg;
    unsigned char lateralCount, lateralX[8], lateralY[8];
    unsigned char brakeCount, brakeX[6], brakeY0[6], brakeY1[6];
    unsigned char driveCount, driveX[6], driveY0[6], driveY1[6];
    unsigned char loadCount, loadX[4], loadY[4];
    unsigned char pad_0x42[9];
    unsigned char surfacePercent[16];
    unsigned char reserved5b[3];
    unsigned char slipCount, slipX[6], slipY[6];
    unsigned char scalePercent;
};

struct CarEquipmentsBaseInfo {
    void *base;
    unsigned int offset;
};

extern const char *DatabasePartsTranslations[80];
extern unsigned long usesHundredfoldCredits(void);
int hiddenByRegion(int restriction);

#if !GT3_LOCALIZED_TEXT
// Japanese part IDs select a snapshot of the catalogue, not a translation index.
// Both axles share the same eleven tyre labels.
#define PART_TEXT(index) DatabasePartsTranslations[index]

const char *g_partLabels[88] = {
    PART_TEXT(78), PART_TEXT(1), PART_TEXT(79), PART_TEXT(73),
    PART_TEXT(78), PART_TEXT(4), PART_TEXT(5), PART_TEXT(6),
    PART_TEXT(8), PART_TEXT(9),
    PART_TEXT(76), PART_TEXT(74),
    PART_TEXT(74), PART_TEXT(76), PART_TEXT(73), PART_TEXT(78),
    PART_TEXT(13), PART_TEXT(14), PART_TEXT(15), PART_TEXT(78),
    PART_TEXT(17), PART_TEXT(18), PART_TEXT(19),
    PART_TEXT(78), PART_TEXT(21), PART_TEXT(22), PART_TEXT(76),
    PART_TEXT(69), PART_TEXT(70), PART_TEXT(71), PART_TEXT(78),
    PART_TEXT(28), PART_TEXT(29), PART_TEXT(30), PART_TEXT(31), PART_TEXT(32), PART_TEXT(78),
    PART_TEXT(34), PART_TEXT(35), PART_TEXT(36),
    PART_TEXT(79), PART_TEXT(69), PART_TEXT(70), PART_TEXT(71),
    PART_TEXT(76), PART_TEXT(74),
    PART_TEXT(78), PART_TEXT(43),
    PART_TEXT(76), PART_TEXT(74),
    PART_TEXT(78), PART_TEXT(46), PART_TEXT(47), PART_TEXT(48),
    PART_TEXT(75), PART_TEXT(73),
    PART_TEXT(51), PART_TEXT(52), PART_TEXT(53), PART_TEXT(54), PART_TEXT(55), PART_TEXT(56),
    PART_TEXT(57), PART_TEXT(58), PART_TEXT(59), PART_TEXT(60), PART_TEXT(61),
    PART_TEXT(51), PART_TEXT(52), PART_TEXT(53), PART_TEXT(54), PART_TEXT(55), PART_TEXT(56),
    PART_TEXT(57), PART_TEXT(58), PART_TEXT(59), PART_TEXT(60), PART_TEXT(61),
    PART_TEXT(78), PART_TEXT(69), PART_TEXT(70), PART_TEXT(71), PART_TEXT(72),
    PART_TEXT(79), PART_TEXT(73), PART_TEXT(78), PART_TEXT(77),
};

const char *g_alternatePartLabels[88] = {
    PART_TEXT(78), PART_TEXT(1), PART_TEXT(79), PART_TEXT(2),
    PART_TEXT(78), PART_TEXT(4), PART_TEXT(5), PART_TEXT(6),
    PART_TEXT(79), PART_TEXT(7),
    PART_TEXT(76), PART_TEXT(10),
    PART_TEXT(79), PART_TEXT(79), PART_TEXT(11), PART_TEXT(78),
    PART_TEXT(13), PART_TEXT(14), PART_TEXT(15), PART_TEXT(78),
    PART_TEXT(17), PART_TEXT(18), PART_TEXT(19),
    PART_TEXT(78), PART_TEXT(21), PART_TEXT(22), PART_TEXT(76),
    PART_TEXT(24), PART_TEXT(25), PART_TEXT(26), PART_TEXT(78),
    PART_TEXT(28), PART_TEXT(29), PART_TEXT(30), PART_TEXT(31), PART_TEXT(32), PART_TEXT(78),
    PART_TEXT(34), PART_TEXT(35), PART_TEXT(36),
    PART_TEXT(79), PART_TEXT(38), PART_TEXT(39), PART_TEXT(40),
    PART_TEXT(76), PART_TEXT(41),
    PART_TEXT(78), PART_TEXT(42),
    PART_TEXT(76), PART_TEXT(74),
    PART_TEXT(78), PART_TEXT(46), PART_TEXT(47), PART_TEXT(48),
    PART_TEXT(75), PART_TEXT(49),
    PART_TEXT(51), PART_TEXT(52), PART_TEXT(53), PART_TEXT(54), PART_TEXT(55), PART_TEXT(56),
    PART_TEXT(57), PART_TEXT(58), PART_TEXT(59), PART_TEXT(60), PART_TEXT(61),
    PART_TEXT(51), PART_TEXT(52), PART_TEXT(53), PART_TEXT(54), PART_TEXT(55), PART_TEXT(56),
    PART_TEXT(57), PART_TEXT(58), PART_TEXT(59), PART_TEXT(60), PART_TEXT(61),
    PART_TEXT(79), PART_TEXT(64), PART_TEXT(65), PART_TEXT(66), PART_TEXT(67),
    PART_TEXT(79), PART_TEXT(68), PART_TEXT(75), PART_TEXT(62),
};

#undef PART_TEXT
#else
static unsigned short g_partLabelIndices[88] = {
    78, 1, 79, 73, 78, 4, 5, 6, 8, 9, 76, 74, 74, 76, 73, 78, 13, 14, 15, 78, 17, 18, 19, 78,
    21, 22, 76, 69, 70, 71, 78, 28, 29, 30, 31, 32, 78, 34, 35, 36, 79, 69, 70, 71, 76, 74, 78, 43,
    76, 74, 78, 46, 47, 48, 75, 73, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 51, 52, 53, 54, 55,
    56, 57, 58, 59, 60, 61, 78, 69, 70, 71, 72, 79, 73, 78, 77, 0,
};
static unsigned short g_alternatePartLabelIndices[88] = {
    78, 1, 79, 2, 78, 4, 5, 6, 79, 7, 76, 10, 79, 79, 11, 78, 13, 14, 15, 78, 17, 18, 19, 78,
    21, 22, 76, 24, 25, 26, 78, 28, 29, 30, 31, 32, 78, 34, 35, 36, 79, 38, 39, 40, 76, 41, 78, 42,
    76, 74, 78, 46, 47, 48, 75, 49, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 51, 52, 53, 54, 55,
    56, 57, 58, 59, 60, 61, 79, 64, 65, 66, 67, 79, 68, 75, 62, 0,
};
#endif

// Translate each part's local grade into the equipment type used by the entry.
int g_brakeTypes[2] = {0, 1};
int g_brakeControllerTypes[2] = {2, 3};
int g_vcdTypes[2] = {85, 86};
int g_clutchTypes[4] = {4, 5, 6, 7};
int g_computerTypes[2] = {8, 9};
int g_displacementTypes[3] = {10, 11, 12};
int g_engineBalanceTypes[2] = {13, 14};
int g_flywheelTypes[4] = {15, 16, 17, 18};
int g_transmissionTypes[4] = {19, 20, 21, 22};
int g_intercoolerTypes[4] = {23, 24, 25, 0};
int g_weightReductionTypes[4] = {26, 27, 28, 29};
int g_otherTypes[6] = {30, 31, 32, 33, 34, 35};
int g_mufflerTypes[4] = {36, 37, 38, 39};
int g_naTuneTypes[4] = {40, 41, 42, 43};
int g_portPolishTypes[2] = {44, 45};
int g_shaftTypes[2] = {46, 47};
int g_aeroTypes[2] = {48, 49};
int g_suspensionTypes[4] = {50, 51, 52, 53};
int g_tcsTypes[2] = {54, 55};
int g_firstSettingTypes[25] = {
    56, 57, 58, 59, 60, 61, 62, 63, 64, 65, 88, 88, 66,
    56, 57, 58, 59, 60, 61, 62, 63, 64, 65, 88, 88
};
int g_secondSettingTypes[25] = {
    67, 68, 69, 70, 71, 72, 73, 74, 75, 76, 88, 88, 77,
    67, 68, 69, 70, 71, 72, 73, 74, 75, 76, 88, 88
};
int g_turbineTypes[5] = {78, 79, 80, 81, 82};
int g_asmTypes[2] = {83, 84};

// Logo names live in their own data-only unit (src/core/garage/maker_logo_names.cpp).
extern const char *makerLogoNames[46];
extern const char *tunerLogoNames[52];

__asm__(".comm __ti17CarSaveEquipments,8,8\n"
        ".comm __ti13CarEquipments,16,16");

extern "C" {
void *rtti_tf_CarDataBase(void) __asm__("__tf11CarDataBase");
extern int rtti_ti_CarDataBase[2] __asm__("__ti11CarDataBase");
extern int rtti_ti_CarSaveEquipments[2] __asm__("__ti17CarSaveEquipments");
extern int rtti_ti_CarEquipments[4] __asm__("__ti13CarEquipments");
void *rtti_tf_CarSaveEquipments(void) __asm__("__tf17CarSaveEquipments");
void *rtti_tf_CarEquipments(void) __asm__("__tf13CarEquipments");
void *constructEquipmentDatabase(void *db);
void destroyEquipmentDatabase(void *db, int flags);
int clampEntrySetting(EntryCarSpec *car, int lowest, int value, int highest);
int interpolateSettingLevel(void *car, int minimum, int maximum, int levels, int level);
unsigned long findEquipmentStageKey(EntryCarSpec *car, int table, int stage);
int loadPresetParts(EntryCarSpec *car, const CarPresetRecord *preset);
int loadEntryPreset(EntryCarSpec *car, unsigned long key);
void loadGearboxSettings(EntryCarSpec *car);
void applyPresetSettings(EntryCarSpec *car, const CarPresetRecord *preset);
void resetCenterDiffSettings(EntryCarSpec *car);
void resetBrakeControllerSettings(EntryCarSpec *car);
void resetAeroDownforceSettings(EntryCarSpec *car);
void loadTurbineDefaultSettings(EntryCarSpec *car);
void loadSuspensionDefaultSettings(EntryCarSpec *car);
void loadLsdDefaultSettings(EntryCarSpec *car);
void loadStabilityControlDefaultSettings(EntryCarSpec *car);
void loadTractionControlDefaultSettings(EntryCarSpec *car);
void buildEntryCarEngineSpec(EntryCarSpec *car, CarEngineSpec *spec);
void applyBrake(EntryCarSpec *, CarEngineSpec *, const BrakeRecord *);
void applyBrakeController(EntryCarSpec *, CarEngineSpec *, const BrakeControllerRecord *);
void applySteering(EntryCarSpec *, CarEngineSpec *, const SteeringRecord *);
void applyChassis(EntryCarSpec *, CarEngineSpec *, const ChassisRecord *);
void applyEngine(EntryCarSpec *, CarEngineSpec *, const EngineRecord *);
void applyCenterDiff(EntryCarSpec *, CarEngineSpec *, const CenterDiffRecord *);
void applyTransmission(EntryCarSpec *, CarEngineSpec *, const TransmissionRecord *);
void applySuspension(EntryCarSpec *, CarEngineSpec *, const SuspensionRecord *);
void applyLsd(EntryCarSpec *, CarEngineSpec *, const LsdRecord *);
void applyFrontTires(EntryCarSpec *, CarEngineSpec *, const TireRecord *);
void applyRearTires(EntryCarSpec *, CarEngineSpec *, const TireRecord *);
void applyTireSurface(EntryCarSpec *, TireSurfaceTables *, const TireCompoundRecord *, const TireSurfaceRecord *);
void applyLightWeight(EntryCarSpec *, CarEngineSpec *, const LightWeightRecord *);
void applyAero(EntryCarSpec *, CarEngineSpec *, const AeroRecord *);
void applyPortPolish(EntryCarSpec *, CarEngineSpec *, const TorqueScaleRecord *);
void applyEngineBalance(EntryCarSpec *, CarEngineSpec *, const EngineTuneRecord *);
void applyDisplacement(EntryCarSpec *, CarEngineSpec *, const TorqueScaleRecord *);
void applyComputer(EntryCarSpec *, CarEngineSpec *, const TorqueScaleRecord *);
void applyNaTune(EntryCarSpec *, CarEngineSpec *, const EngineTuneRecord *);
void applyTurbine(EntryCarSpec *, CarEngineSpec *, const TurbineRecord *);
void applyFlywheel(EntryCarSpec *, CarEngineSpec *, const FlywheelRecord *);
void applyClutch(EntryCarSpec *, CarEngineSpec *, const ClutchRecord *);
void applyPropellerShaft(EntryCarSpec *, CarEngineSpec *, const PropellerShaftRecord *);
void applyMuffler(EntryCarSpec *, CarEngineSpec *, const TorqueScaleRecord *);
void applyIntercooler(EntryCarSpec *, CarEngineSpec *, const TorqueScaleRecord *);
void applyStabilityControl(EntryCarSpec *, CarEngineSpec *, const StabilityControlRecord *);
void applyTractionControl(EntryCarSpec *, CarEngineSpec *, const TractionControlRecord *);
void raceSubunitHook(void);
}

void clearEntryEquipment(EntryCarSpec *car);
void recalculateGears(EntryCarSpec *car);
unsigned long defaultEquipmentKey(const void *car, int table);
int equipmentVcdValue20(const EquipmentRecords *car);
int hasStockTurbine(const void *parts);
int brakePartType(const void *parts);
int brakeControllerPartType(const void *parts);
int vcdPartType(const void *parts);
int transmissionPartType(const void *parts);
int suspensionType(const void *parts);
int otherPartType(const void *parts);
int aeroPartType(const void *parts);
int asmPartType(const void *parts);
int tcsPartType(const void *parts);
int weightReductionPartType(const void *parts);
int portPolishPartType(const void *parts);
int engineBalancePartType(const void *parts);
int displacementPartType(const void *parts);
int computerPartType(const void *parts);
int naTunePartType(const void *parts);
int turbinePartType(const void *parts);
int flywheelPartType(const void *parts);
int clutchPartType(const void *parts);
int propellerShaftPartType(const void *parts);
int intercoolerPartType(const void *parts);
int mufflerPartType(const void *parts);
const char *tuningPartLabel(int partId);
int equipmentGrade(const CarEquipmentState *car, int part);
unsigned long equipmentKey(const CarEquipmentState *car, int type);
int acceptsDefaultEquipment(const CarEquipmentState *car, int type);
unsigned long resolveEquipment(const CarEquipmentState *car, int part);
int equipmentCarRecordValue224(const void *parts);
int tunerLogoIndex(const void *parts);
int equipmentCarFlags(const void *parts);
int tireStage12(const void *car);
int tireStage10(const void *car);
int tireStage11(const void *car);
int tireStagesThrough12(const void *car);
int setTireStage(EntryParts *car, int stage);

extern const VirtualSlot equipmentDispatch[];

struct CarDatabaseView : ParameterFiles {
    const void *dispatch;
    CarDatabaseView() { constructEquipmentDatabase(this); }
    ~CarDatabaseView() { destroyEquipmentDatabase(this, 0); }
};

/* A car, its fitted parts and their settings, laid out as EntryCarSpec, with the
   database that describes them. */
struct EquipmentEntry {
    unsigned long id;
    unsigned int color;
    int colorIndex;
    unsigned short mode;
    unsigned long keys[27];
    int settings[56];
    CarDatabaseView database;
    int selected;
    EquipmentEntry() __asm__("constructCarEquipments");
};

/* Starts with no car, reading the database the game has already loaded. */
EquipmentEntry::EquipmentEntry() {
    database.dispatch = reinterpret_cast<const int *>(equipmentDispatch);
    clearEntryEquipment(reinterpret_cast<EntryCarSpec *>(this));
    copyDatabaseView(&database, &g_regulationDatabase);
}

extern "C" void destroyCarEquipments(void *equipments, int flags) {
    EquipmentEntry *entry = static_cast<EquipmentEntry *>(equipments);
    entry->database.dispatch = equipmentDispatch;
    destroyEquipmentDatabase(&entry->database, 0);
    if (flags & 1)
        __builtin_delete(entry);
}

CarEquipmentState *copyEquipment(CarEquipmentState *dest, const CarEquipmentState *src) {
    copyBytes(dest, src, sizeof(*dest));
    return dest;
}
static inline void refreshPartSettings(EntryCarSpec *car) {
    loadGearboxSettings(car);
    resetCenterDiffSettings(car);
    resetBrakeControllerSettings(car);
    resetAeroDownforceSettings(car);
    loadTurbineDefaultSettings(car);
    loadSuspensionDefaultSettings(car);
    loadLsdDefaultSettings(car);
    loadStabilityControlDefaultSettings(car);
    loadTractionControlDefaultSettings(car);
    recalculateGears(car);
}

// Car and preset records share the part columns, in database rather than equipment order.
template <class Record>
static inline void readPartKeys(EntryCarSpec *car, const Record *record) {
    car->keys[PART_KEY_BRAKE] = record->parts.brake;
    car->keys[PART_KEY_BRAKE_CONTROLLER] = record->parts.brakeController;
    car->keys[PART_KEY_CHASSIS] = record->parts.chassis;
    car->keys[PART_KEY_ENGINE] = record->parts.engine;
    car->keys[PART_KEY_CENTER_DIFF] = record->parts.centerDiff;
    car->keys[PART_KEY_GEARBOX] = record->parts.gearbox;
    car->keys[PART_KEY_SUSPENSION] = record->parts.suspension;
    car->keys[PART_KEY_LSD] = record->parts.lsd;
    car->keys[PART_KEY_FRONT_TIRE] = record->parts.frontTire;
    car->keys[PART_KEY_REAR_TIRE] = record->parts.rearTire;
    car->keys[PART_KEY_STEERING] = record->parts.steering;
    car->keys[PART_KEY_LIGHT_WEIGHT] = record->parts.lightWeight;
    car->keys[PART_KEY_AERO] = record->parts.aero;
    car->keys[PART_KEY_PORT_POLISH] = record->parts.portPolish;
    car->keys[PART_KEY_ENGINE_BALANCE] = record->parts.engineBalance;
    car->keys[PART_KEY_DISPLACEMENT] = record->parts.displacement;
    car->keys[PART_KEY_COMPUTER] = record->parts.computer;
    car->keys[PART_KEY_NA_TUNE] = record->parts.naTune;
    car->keys[PART_KEY_TURBINE] = record->parts.turbine;
    car->keys[PART_KEY_FLYWHEEL] = record->parts.flywheel;
    car->keys[PART_KEY_CLUTCH] = record->parts.clutch;
    car->keys[PART_KEY_PROPELLER_SHAFT] = record->parts.propellerShaft;
    car->keys[PART_KEY_MUFFLER] = record->parts.muffler;
    car->keys[PART_KEY_INTERCOOLER] = record->parts.intercooler;
    car->keys[PART_KEY_STABILITY_CONTROL] = record->parts.stabilityControl;
    car->keys[PART_KEY_TRACTION_CONTROL] = record->parts.tractionControl;
    car->keys[PART_KEY_WHEEL] = record->parts.wheel;
}

static inline void *fittedPart(const void *parts, CarPartTable table, CarPartKey place) {
    const EntryCarSpec *car = static_cast<const EntryCarSpec *>(parts);
    const void *db = car->database;
    unsigned long key = car->keys[place];
    if (!key)
        return 0;
    return findCarDatabaseRecord(db, table, key);
}

enum { upperTireBank = 13 };

void clearEntryEquipment(EntryCarSpec *car) {
    car->id = 0;
    car->color = ~0u;
    car->colorIndex = -1;
    car->mode = 0;
    car->keys[PART_KEY_BRAKE] = 0;
    car->keys[PART_KEY_BRAKE_CONTROLLER] = 0;
    car->keys[PART_KEY_CHASSIS] = 0;
    car->keys[PART_KEY_ENGINE] = 0;
    car->keys[PART_KEY_CENTER_DIFF] = 0;
    car->keys[PART_KEY_GEARBOX] = 0;
    car->keys[PART_KEY_SUSPENSION] = 0;
    car->keys[PART_KEY_LSD] = 0;
    car->keys[PART_KEY_FRONT_TIRE] = 0;
    car->keys[PART_KEY_REAR_TIRE] = 0;
    car->keys[PART_KEY_LIGHT_WEIGHT] = 0;
    car->keys[PART_KEY_AERO] = 0;
    car->keys[PART_KEY_PORT_POLISH] = 0;
    car->keys[PART_KEY_ENGINE_BALANCE] = 0;
    car->keys[PART_KEY_DISPLACEMENT] = 0;
    car->keys[PART_KEY_COMPUTER] = 0;
    car->keys[PART_KEY_NA_TUNE] = 0;
    car->keys[PART_KEY_TURBINE] = 0;
    car->keys[PART_KEY_FLYWHEEL] = 0;
    car->keys[PART_KEY_CLUTCH] = 0;
    car->keys[PART_KEY_PROPELLER_SHAFT] = 0;
    car->keys[PART_KEY_MUFFLER] = 0;
    car->keys[PART_KEY_INTERCOOLER] = 0;
    car->keys[PART_KEY_STABILITY_CONTROL] = 0;
    car->keys[PART_KEY_TRACTION_CONTROL] = 0;
    car->keys[PART_KEY_WHEEL] = 0;
    car->settings[SETTING_TORQUE_SCALE] = 0;
    car->selected = EntryUnselected;
}

extern "C" int loadPresetParts(EntryCarSpec *car, const CarPresetRecord *preset) {
    readPartKeys(car, preset);
    refreshPartSettings(car);
    car->id = preset->carKey;
    return 1;
}

int EntryCarSpec::setCarId(unsigned long key) {
    if (loadEntryPreset(this, key)) return 1;
    const CarCatalogRecord *record = (const CarCatalogRecord *)findCarDatabaseRecord(
        database, PART_TABLE_CAR, key);
    if (!record) return 0;
    readPartKeys(this, record);
    if (!setColorIndex(0)) return 0;
    refreshPartSettings(this);
    id = key;
    mode = record->mode;
    return 1;
}

extern "C" int loadEntryPreset(EntryCarSpec *car, unsigned long key) {
    CarPresetRecord *preset = (CarPresetRecord *)findCarDatabaseRecord(
        car->database, PART_TABLE_PRESET, key);
    if (!preset || !loadPresetParts(car, preset)) return 0;
    applyPresetSettings(car, preset);
    return 1;
}

extern "C" void loadGearboxSettings(EntryCarSpec *car) {
    TransmissionRecord *gear = (TransmissionRecord *)findCarDatabaseRecord(
        car->database, PART_TABLE_GEARBOX, car->keys[PART_KEY_GEARBOX]);
    car->settings[SETTING_GEAR_RATIOS] = gear->ratios[0];
    car->settings[SETTING_GEAR_RATIOS + 1] = gear->ratios[1];
    car->settings[SETTING_GEAR_RATIOS + 2] = gear->ratios[2];
    car->settings[SETTING_GEAR_RATIOS + 3] = gear->ratios[3];
    car->settings[SETTING_GEAR_RATIOS + 4] = gear->ratios[4];
    car->settings[SETTING_GEAR_RATIOS + 5] = gear->ratios[5];
    car->settings[SETTING_GEAR_RATIOS + 6] = gear->ratios[6];
    car->settings[SETTING_GEAR_RATIOS + 7] = gear->ratios[7];
    car->settings[SETTING_FINAL_DRIVE] =
        clampEntrySetting(car, gear->minFinalDrive, gear->defaultFinalDrive, gear->maxFinalDrive);
    car->settings[SETTING_TOP_SPEED] =
        clampEntrySetting(car, gear->minTopSpeed, gear->defaultTopSpeed, gear->maxTopSpeed);
    car->settings[SETTING_DEFAULT_FINAL_DRIVE] = car->settings[SETTING_FINAL_DRIVE];
}

extern "C" void resetCenterDiffSettings(EntryCarSpec *car) {
    const CenterDiffRecord *part = (const CenterDiffRecord *)findCarDatabaseRecord(
        car->database, PART_TABLE_CENTER_DIFF, car->keys[PART_KEY_CENTER_DIFF]);
    car->settings[SETTING_CENTER_DIFF] =
        clampEntrySetting(car, part->minimum, part->defaultValue, part->maximum);
}

extern "C" void resetBrakeControllerSettings(EntryCarSpec *car) {
    const BrakeControllerRecord *part = (const BrakeControllerRecord *)findCarDatabaseRecord(
        car->database, PART_TABLE_BRAKE_CONTROLLER, car->keys[PART_KEY_BRAKE_CONTROLLER]);
    // Both axles start from the same default level.
    car->settings[SETTING_BRAKE_FRONT] = clampEntrySetting(car, 1, part->defaultLevel, part->frontLevels);
    car->settings[SETTING_BRAKE_REAR] = clampEntrySetting(car, 1, part->defaultLevel, part->rearLevels);
}

extern "C" void resetAeroDownforceSettings(EntryCarSpec *car) {
    const AeroRecord *part = (const AeroRecord *)findCarDatabaseRecord(
        car->database, PART_TABLE_AERO, car->keys[PART_KEY_AERO]);
    car->settings[SETTING_DOWNFORCE_FRONT] =
        clampEntrySetting(car, part->frontMin, part->frontDefault, part->frontMax);
    car->settings[SETTING_DOWNFORCE_REAR] =
        clampEntrySetting(car, part->rearMin, part->rearDefault, part->rearMax);
}

extern "C" void loadTurbineDefaultSettings(EntryCarSpec *car) {
    const TurbineRecord *part = (const TurbineRecord *)findCarDatabaseRecord(
        car->database, PART_TABLE_TURBINE, car->keys[PART_KEY_TURBINE]);
    car->settings[SETTING_BOOST_0] = part->stages[0].boost;
    car->settings[SETTING_BOOST_RPM_0] = part->stages[0].rpm;
    car->settings[SETTING_BOOST_RESPONSE_0] = part->stages[0].response;
    car->settings[SETTING_BOOST_1] = part->stages[1].boost;
    car->settings[SETTING_BOOST_RPM_1] = part->stages[1].rpm;
    car->settings[SETTING_BOOST_RESPONSE_1] = part->stages[1].response;
}

extern "C" void loadSuspensionDefaultSettings(EntryCarSpec *car) {
    const SuspensionRecord *part = (const SuspensionRecord *)findCarDatabaseRecord(
        car->database, PART_TABLE_SUSPENSION, car->keys[PART_KEY_SUSPENSION]);
    car->settings[SETTING_TOE_FRONT] = part->toe[0].defaultValue;
    car->settings[SETTING_TOE_REAR] = part->toe[1].defaultValue;
    car->settings[SETTING_CAMBER_FRONT] =
        clampEntrySetting(car, part->camber[0].minimum, part->camber[0].defaultValue,
            part->camber[0].maximum);
    car->settings[SETTING_CAMBER_REAR] =
        clampEntrySetting(car, part->camber[1].minimum, part->camber[1].defaultValue,
            part->camber[1].maximum);
    car->settings[SETTING_HEIGHT_FRONT] =
        clampEntrySetting(car, part->heightLimit[0].minimum, part->heightLimit[0].defaultValue,
            part->heightLimit[0].maximum);
    car->settings[SETTING_HEIGHT_REAR] =
        clampEntrySetting(car, part->heightLimit[1].minimum, part->heightLimit[1].defaultValue,
            part->heightLimit[1].maximum);
    car->settings[SETTING_SPRING_RATE_FRONT] =
        clampEntrySetting(car, part->springRate[0].minimum, part->springRate[0].defaultValue,
            part->springRate[0].maximum);
    car->settings[SETTING_SPRING_RATE_REAR] =
        clampEntrySetting(car, part->springRate[1].minimum, part->springRate[1].defaultValue,
            part->springRate[1].maximum);
    car->settings[SETTING_SPRING_PERCENT_FRONT] = part->springPercent[0];
    car->settings[SETTING_SPRING_PERCENT_REAR] = part->springPercent[1];
    int step0 = part->boundFront.levels;
    car->settings[SETTING_BOUND_FRONT_0] =
        clampEntrySetting(car, 1, part->boundFront.rates[0].defaultValue, step0);
    car->settings[SETTING_BOUND_FRONT_1] =
        clampEntrySetting(car, 1, part->boundFront.rates[1].defaultValue, step0);
    int step1 = part->reboundFront.levels;
    car->settings[SETTING_REBOUND_FRONT_0] =
        clampEntrySetting(car, 1, part->reboundFront.rates[0].defaultValue, step1);
    car->settings[SETTING_REBOUND_FRONT_1] =
        clampEntrySetting(car, 1, part->reboundFront.rates[1].defaultValue, step1);
    int step2 = part->boundRear.levels;
    car->settings[SETTING_BOUND_REAR_0] =
        clampEntrySetting(car, 1, part->boundRear.rates[0].defaultValue, step2);
    car->settings[SETTING_BOUND_REAR_1] =
        clampEntrySetting(car, 1, part->boundRear.rates[1].defaultValue, step2);
    int step3 = part->reboundRear.levels;
    car->settings[SETTING_REBOUND_REAR_0] =
        clampEntrySetting(car, 1, part->reboundRear.rates[0].defaultValue, step3);
    car->settings[SETTING_REBOUND_REAR_1] =
        clampEntrySetting(car, 1, part->reboundRear.rates[1].defaultValue, step3);
    car->settings[SETTING_STABILIZER_FRONT] =
        clampEntrySetting(car, 1, part->stabilizer[0].level.defaultValue,
            part->stabilizer[0].levels);
    car->settings[SETTING_STABILIZER_REAR] =
        clampEntrySetting(car, 1, part->stabilizer[1].level.defaultValue,
            part->stabilizer[1].levels);
}

extern "C" void loadLsdDefaultSettings(EntryCarSpec *car) {
    const LsdRecord *part = (const LsdRecord *)findCarDatabaseRecord(
        car->database, PART_TABLE_LSD, car->keys[PART_KEY_LSD]);
    car->settings[SETTING_LSD_INITIAL_FRONT] =
        clampEntrySetting(car, part->axles[0].initial.minimum,
            part->axles[0].initial.defaultValue, part->axles[0].initial.maximum);
    car->settings[SETTING_LSD_INITIAL_REAR] =
        clampEntrySetting(car, part->axles[1].initial.minimum,
            part->axles[1].initial.defaultValue, part->axles[1].initial.maximum);
    car->settings[SETTING_LSD_ACCEL_FRONT] =
        clampEntrySetting(car, part->axles[0].accel.minimum, part->axles[0].accel.defaultValue,
            part->axles[0].accel.maximum);
    car->settings[SETTING_LSD_ACCEL_REAR] =
        clampEntrySetting(car, part->axles[1].accel.minimum, part->axles[1].accel.defaultValue,
            part->axles[1].accel.maximum);
    car->settings[SETTING_LSD_DECEL_FRONT] =
        clampEntrySetting(car, part->axles[0].decel.minimum, part->axles[0].decel.defaultValue,
            part->axles[0].decel.maximum);
    car->settings[SETTING_LSD_DECEL_REAR] =
        clampEntrySetting(car, part->axles[1].decel.minimum, part->axles[1].decel.defaultValue,
            part->axles[1].decel.maximum);
}

extern "C" void loadStabilityControlDefaultSettings(EntryCarSpec *car) {
    const StabilityControlRecord *part = (const StabilityControlRecord *)findCarDatabaseRecord(
        car->database, PART_TABLE_STABILITY_CONTROL, car->keys[PART_KEY_STABILITY_CONTROL]);
    car->settings[SETTING_STABILITY_0] = clampEntrySetting(car, 1, part->brakeRateDefault, part->brakeRateLevels);
    car->settings[SETTING_STABILITY_1] = clampEntrySetting(car, 1, part->brakeCutDefault, part->brakeCutLevels);
    car->settings[SETTING_STABILITY_2] = clampEntrySetting(car, 1, part->throttleRateDefault, part->throttleRateLevels);
    car->settings[SETTING_STABILITY_3] = clampEntrySetting(car, 1, part->throttleCutDefault, part->throttleCutLevels);
}

extern "C" void loadTractionControlDefaultSettings(EntryCarSpec *car) {
    const TractionControlRecord *part = (const TractionControlRecord *)findCarDatabaseRecord(
        car->database, PART_TABLE_TRACTION_CONTROL, car->keys[PART_KEY_TRACTION_CONTROL]);
    car->settings[SETTING_TRACTION_CONTROL] =
        clampEntrySetting(car, 1, part->defaultLevel, part->levels);
}

extern "C" void buildEntryCarEngineSpec(EntryCarSpec *car, CarEngineSpec *spec) {
    typedef void (*ApplyFn)(EntryCarSpec *, CarEngineSpec *, void *);
    void *db = car->database;
    spec->startScaleRaw = 100;
    spec->boostLimitTenths = 0;
    spec->endScaleRaw = 1000;
    applyBrake(car, spec, (const BrakeRecord *)findCarDatabaseRecord(db, PART_TABLE_BRAKE, car->keys[PART_KEY_BRAKE]));
    applyBrakeController(car, spec, (const BrakeControllerRecord *)findCarDatabaseRecord(db, PART_TABLE_BRAKE_CONTROLLER, car->keys[PART_KEY_BRAKE_CONTROLLER]));
    applySteering(car, spec, (const SteeringRecord *)findCarDatabaseRecord(db, PART_TABLE_STEERING, car->keys[PART_KEY_STEERING]));
    applyChassis(car, spec, (const ChassisRecord *)findCarDatabaseRecord(db, PART_TABLE_CHASSIS, car->keys[PART_KEY_CHASSIS]));
    applyEngine(car, spec, (const EngineRecord *)findCarDatabaseRecord(db, PART_TABLE_ENGINE, car->keys[PART_KEY_ENGINE]));
    applyCenterDiff(car, spec, (const CenterDiffRecord *)findCarDatabaseRecord(db, PART_TABLE_CENTER_DIFF, car->keys[PART_KEY_CENTER_DIFF]));
    applyTransmission(car, spec, (const TransmissionRecord *)findCarDatabaseRecord(db, PART_TABLE_GEARBOX, car->keys[PART_KEY_GEARBOX]));
    applySuspension(car, spec, (const SuspensionRecord *)findCarDatabaseRecord(db, PART_TABLE_SUSPENSION, car->keys[PART_KEY_SUSPENSION]));
    applyLsd(car, spec, (const LsdRecord *)findCarDatabaseRecord(db, PART_TABLE_LSD, car->keys[PART_KEY_LSD]));
    applyFrontTires(car, spec, (const TireRecord *)findCarDatabaseRecord(db, PART_TABLE_FRONT_TIRE, car->keys[PART_KEY_FRONT_TIRE]));
    applyRearTires(car, spec, (const TireRecord *)findCarDatabaseRecord(db, PART_TABLE_REAR_TIRE, car->keys[PART_KEY_REAR_TIRE]));
    if (car->keys[PART_KEY_LIGHT_WEIGHT] != 0) {
        applyLightWeight(car, spec, (const LightWeightRecord *)findCarDatabaseRecord(db, PART_TABLE_LIGHT_WEIGHT, car->keys[PART_KEY_LIGHT_WEIGHT]));
    }
    applyAero(car, spec, (const AeroRecord *)findCarDatabaseRecord(db, PART_TABLE_AERO, car->keys[PART_KEY_AERO]));
    if (car->keys[PART_KEY_PORT_POLISH] != 0) {
        applyPortPolish(car, spec, (const TorqueScaleRecord *)findCarDatabaseRecord(db, PART_TABLE_PORT_POLISH, car->keys[PART_KEY_PORT_POLISH]));
    }
    if (car->keys[PART_KEY_ENGINE_BALANCE] != 0) {
        applyEngineBalance(car, spec, (const EngineTuneRecord *)findCarDatabaseRecord(db, PART_TABLE_ENGINE_BALANCE, car->keys[PART_KEY_ENGINE_BALANCE]));
    }
    if (car->keys[PART_KEY_DISPLACEMENT] != 0) {
        applyDisplacement(car, spec, (const TorqueScaleRecord *)findCarDatabaseRecord(db, PART_TABLE_DISPLACEMENT, car->keys[PART_KEY_DISPLACEMENT]));
    }
    if (car->keys[PART_KEY_COMPUTER] != 0) {
        applyComputer(car, spec, (const TorqueScaleRecord *)findCarDatabaseRecord(db, PART_TABLE_COMPUTER, car->keys[PART_KEY_COMPUTER]));
    }
    if (car->keys[PART_KEY_NA_TUNE] != 0) {
        applyNaTune(car, spec, (const EngineTuneRecord *)findCarDatabaseRecord(db, PART_TABLE_NA_TUNE, car->keys[PART_KEY_NA_TUNE]));
    }
    if (car->keys[PART_KEY_TURBINE] != 0) {
        applyTurbine(car, spec, (const TurbineRecord *)findCarDatabaseRecord(db, PART_TABLE_TURBINE, car->keys[PART_KEY_TURBINE]));
    }
    if (car->keys[PART_KEY_FLYWHEEL] != 0) {
        applyFlywheel(car, spec, (const FlywheelRecord *)findCarDatabaseRecord(db, PART_TABLE_FLYWHEEL, car->keys[PART_KEY_FLYWHEEL]));
    }
    if (car->keys[PART_KEY_CLUTCH] != 0) {
        applyClutch(car, spec, (const ClutchRecord *)findCarDatabaseRecord(db, PART_TABLE_CLUTCH, car->keys[PART_KEY_CLUTCH]));
    }
    if (car->keys[PART_KEY_PORT_POLISH] != 0) {
        applyPortPolish(car, spec, (const TorqueScaleRecord *)findCarDatabaseRecord(db, PART_TABLE_PORT_POLISH, car->keys[PART_KEY_PORT_POLISH]));
    }
    if (car->keys[PART_KEY_PROPELLER_SHAFT] != 0) {
        applyPropellerShaft(car, spec, (const PropellerShaftRecord *)findCarDatabaseRecord(db, PART_TABLE_PROPELLER_SHAFT, car->keys[PART_KEY_PROPELLER_SHAFT]));
    }
    if (car->keys[PART_KEY_MUFFLER] != 0) {
        applyMuffler(car, spec, (const TorqueScaleRecord *)findCarDatabaseRecord(db, PART_TABLE_MUFFLER, car->keys[PART_KEY_MUFFLER]));
    }
    if (car->keys[PART_KEY_INTERCOOLER] != 0) {
        applyIntercooler(car, spec, (const TorqueScaleRecord *)findCarDatabaseRecord(db, PART_TABLE_INTERCOOLER, car->keys[PART_KEY_INTERCOOLER]));
    }
    if (car->keys[PART_KEY_STABILITY_CONTROL] != 0) {
        applyStabilityControl(car, spec, (const StabilityControlRecord *)findCarDatabaseRecord(db, PART_TABLE_STABILITY_CONTROL, car->keys[PART_KEY_STABILITY_CONTROL]));
    }
    if (car->keys[PART_KEY_TRACTION_CONTROL] != 0) {
        applyTractionControl(car, spec, (const TractionControlRecord *)findCarDatabaseRecord(db, PART_TABLE_TRACTION_CONTROL, car->keys[PART_KEY_TRACTION_CONTROL]));
    }
    if (car->keys[PART_KEY_WHEEL] != 0) {
        ((ApplyFn)raceSubunitHook)(car, spec, findCarDatabaseRecord(db, PART_TABLE_WHEEL, car->keys[PART_KEY_WHEEL]));
    }
    spec->rollInertiaHundreds = spec->yawInertiaHundreds / 2;
    spec->pitchInertiaHundreds = spec->yawInertiaHundreds;
    for (int gear = spec->gearCount + 1; gear < 8; ++gear) {
        spec->ratios[gear] = -1;
    }
    for (int idx = spec->numPoints; idx < 16; ++idx) {
        spec->rpmPoints[idx] = 255;
        spec->torqueRaw[idx] = 0;
    }
    if (car->settings[SETTING_TORQUE_SCALE] != 0) {
        spec->baseScaleRaw = car->settings[SETTING_TORQUE_SCALE];
    }
    spec->reservedHeader[5] = 9;
}

extern "C" void applyBrake(EntryCarSpec *, CarEngineSpec *spec, const BrakeRecord *part) {
    spec->brakeRaw[0] = part->torqueRaw[0];
    spec->brakeRaw[1] = part->torqueRaw[1];
    spec->handBrakeRaw = part->handTorqueRaw;
}

extern "C" void applyBrakeController(EntryCarSpec *car, CarEngineSpec *spec, const BrakeControllerRecord *part) {
    spec->downforceScaleRaw[0] =
        interpolateSettingLevel(car, part->frontMin, part->frontMax, part->frontLevels,
            car->settings[SETTING_BRAKE_FRONT]);
    spec->downforceScaleRaw[1] =
        interpolateSettingLevel(car, part->rearMin, part->rearMax, part->rearLevels,
            car->settings[SETTING_BRAKE_REAR]);
}

extern "C" void applySteering(EntryCarSpec *, CarEngineSpec *spec, const SteeringRecord *part) {
    spec->maxSteerDeg = part->maxSteerDeg;
    spec->tireCurve[1].count = 6;
    spec->tireCurve[1].x[0] = part->rearTire.x[0];
    spec->tireCurve[1].x[1] = part->rearTire.x[1];
    spec->tireCurve[1].x[2] = part->rearTire.x[2];
    spec->tireCurve[1].x[3] = part->rearTire.x[3];
    spec->tireCurve[1].x[4] = part->rearTire.x[4];
    spec->tireCurve[1].x[5] = part->rearTire.x[5];
    spec->tireCurve[1].y[0] = part->rearTire.y[0];
    spec->tireCurve[1].y[1] = part->rearTire.y[1];
    spec->tireCurve[1].y[2] = part->rearTire.y[2];
    spec->tireCurve[1].y[3] = part->rearTire.y[3];
    spec->tireCurve[1].y[4] = part->rearTire.y[4];
    spec->tireCurve[1].y[5] = part->rearTire.y[5];
    spec->steerCurve.count = 6;
    spec->steerCurve.x[0] = part->steer.x[0];
    spec->steerCurve.x[1] = part->steer.x[1];
    spec->steerCurve.x[2] = part->steer.x[2];
    spec->steerCurve.x[3] = part->steer.x[3];
    spec->steerCurve.x[4] = part->steer.x[4];
    spec->steerCurve.x[5] = part->steer.x[5];
    spec->steerCurve.y[0] = part->steer.y[0];
    spec->steerCurve.y[1] = part->steer.y[1];
    spec->steerCurve.y[2] = part->steer.y[2];
    spec->steerCurve.y[3] = part->steer.y[3];
    spec->steerCurve.y[4] = part->steer.y[4];
    spec->steerCurve.y[5] = part->steer.y[5];
    spec->tireCurve[0].count = 6;
    spec->tireCurve[0].x[0] = part->frontTire.x[0];
    spec->tireCurve[0].x[1] = part->frontTire.x[1];
    spec->tireCurve[0].x[2] = part->frontTire.x[2];
    spec->tireCurve[0].x[3] = part->frontTire.x[3];
    spec->tireCurve[0].x[4] = part->frontTire.x[4];
    spec->tireCurve[0].x[5] = part->frontTire.x[5];
    spec->tireCurve[0].y[0] = part->frontTire.y[0];
    spec->tireCurve[0].y[1] = part->frontTire.y[1];
    spec->tireCurve[0].y[2] = part->frontTire.y[2];
    spec->tireCurve[0].y[3] = part->frontTire.y[3];
    spec->tireCurve[0].y[4] = part->frontTire.y[4];
    spec->tireCurve[0].y[5] = part->frontTire.y[5];
}

extern "C" void applyChassis(EntryCarSpec *, CarEngineSpec *spec, const ChassisRecord *part) {
    spec->frontWeightPercent = part->frontWeightPercent;
    spec->tireGripRaw[0] = part->frontGripRaw + 124;
    spec->tireGripRaw[1] = part->rearGripRaw + 124;
    spec->axleBaseMm = part->wheelBaseMm;
    spec->massKg = part->massKg;
    spec->yawInertiaHundreds = part->yawInertiaHundreds;
    spec->gravityHeightRaw = part->gravityHeightRaw;
    spec->wheelbaseMm = part->lengthMm;
}

extern "C" void applyEngine(EntryCarSpec *, CarEngineSpec *spec, const EngineRecord *part) {
    spec->torqueRaw[0] = part->torqueRaw[0];
    spec->torqueRaw[1] = part->torqueRaw[1];
    spec->torqueRaw[2] = part->torqueRaw[2];
    spec->torqueRaw[3] = part->torqueRaw[3];
    spec->torqueRaw[4] = part->torqueRaw[4];
    spec->torqueRaw[5] = part->torqueRaw[5];
    spec->torqueRaw[6] = part->torqueRaw[6];
    spec->torqueRaw[7] = part->torqueRaw[7];
    spec->torqueRaw[8] = part->torqueRaw[8];
    spec->torqueRaw[9] = part->torqueRaw[9];
    spec->torqueRaw[10] = part->torqueRaw[10];
    spec->torqueRaw[11] = part->torqueRaw[11];
    spec->torqueRaw[12] = part->torqueRaw[12];
    spec->torqueRaw[13] = part->torqueRaw[13];
    spec->torqueRaw[14] = part->torqueRaw[14];
    spec->torqueRaw[15] = part->torqueRaw[15];
    spec->baseScaleRaw = part->baseScaleTenths * 10;
    spec->shiftMarginTens = part->shiftMarginTens;
    spec->idleRpmTens = part->idleRpmTens;
    spec->redlineHundreds = part->redlineHundreds;
    spec->shiftRpmHundreds = part->shiftRpmHundreds;
    spec->rpmPoints[0] = part->rpmPoints[0];
    spec->rpmPoints[1] = part->rpmPoints[1];
    spec->rpmPoints[2] = part->rpmPoints[2];
    spec->rpmPoints[3] = part->rpmPoints[3];
    spec->rpmPoints[4] = part->rpmPoints[4];
    spec->rpmPoints[5] = part->rpmPoints[5];
    spec->rpmPoints[6] = part->rpmPoints[6];
    spec->rpmPoints[7] = part->rpmPoints[7];
    spec->rpmPoints[8] = part->rpmPoints[8];
    spec->rpmPoints[9] = part->rpmPoints[9];
    spec->rpmPoints[10] = part->rpmPoints[10];
    spec->rpmPoints[11] = part->rpmPoints[11];
    spec->rpmPoints[12] = part->rpmPoints[12];
    spec->rpmPoints[13] = part->rpmPoints[13];
    spec->rpmPoints[14] = part->rpmPoints[14];
    spec->rpmPoints[15] = part->rpmPoints[15];
    spec->numPoints = part->numPoints;
}

extern "C" void applyCenterDiff(EntryCarSpec *, CarEngineSpec *spec, const CenterDiffRecord *part) {
    spec->torqueSplit = part->defaultValue;
    spec->driveLayout = part->driveLayout;
    spec->centerDiff = part->centerDiff;
    spec->flywheelRaw = part->flywheelRaw;
    spec->wheelInertiaRaw[0] = part->wheelInertiaRaw[0];
    spec->wheelInertiaRaw[1] = part->wheelInertiaRaw[1];
    spec->wheelMassRaw[0] = part->wheelMassRaw[0];
    spec->wheelMassRaw[1] = part->wheelMassRaw[1];
    spec->flywheelInertiaRaw = part->flywheelInertiaRaw;
}

extern "C" void applyTransmission(EntryCarSpec *car, CarEngineSpec *spec, const TransmissionRecord *part) {
    for (int i = 0; i < 8; ++i) {
        spec->ratios[i] = car->settings[SETTING_GEAR_RATIOS + i];
    }
    spec->finalDrive = car->settings[SETTING_FINAL_DRIVE];
    spec->topSpeedTens = car->settings[SETTING_TOP_SPEED];
    spec->gearCount = part->gearCount;
    spec->autoGearing = 0;
}

extern "C" void applySuspension(EntryCarSpec *car, CarEngineSpec *spec, const SuspensionRecord *part) {
    spec->height[0] = part->height[0];
    spec->height[1] = part->height[1];
    spec->bumpHeightMm[0] = part->bumpHeight[0];
    spec->bumpHeightMm[1] = part->bumpHeight[1];
    spec->dampers[0][2] = part->bumpRate[0];
    spec->dampers[1][2] = part->bumpRate[1];
    spec->aeroAngle[0][0] = part->aeroAngleFront[0];
    spec->aeroAngle[0][1] = part->aeroAngleFront[1];
    spec->aeroAngle[0][2] = part->aeroAngleFront[2];
    spec->aeroAngle[0][3] = part->aeroAngleFront[3];
    spec->aeroForce[0][0] = part->aeroForceFront[0];
    spec->aeroForce[0][1] = part->aeroForceFront[1];
    spec->aeroForce[0][2] = part->aeroForceFront[2];
    spec->aeroForce[0][3] = part->aeroForceFront[3];
    spec->aeroAngle[1][0] = part->aeroAngleRear[0];
    spec->aeroAngle[1][1] = part->aeroAngleRear[1];
    spec->aeroAngle[1][2] = part->aeroAngleRear[2];
    spec->aeroAngle[1][3] = part->aeroAngleRear[3];
    spec->aeroForce[1][0] = part->aeroForceRear[0];
    spec->aeroForce[1][1] = part->aeroForceRear[1];
    spec->aeroForce[1][2] = part->aeroForceRear[2];
    spec->aeroForce[1][3] = part->aeroForceRear[3];
    spec->toe[0] = part->toeAngle[0];
    spec->toe[1] = part->toeAngle[1];
    spec->dampers[0][3] = part->unsprungMass[0];
    spec->dampers[1][3] = part->unsprungMass[1];
    spec->dampers[0][4] = part->damperRateFront[0];
    spec->dampers[0][6] = part->damperRateFront[1];
    spec->dampers[0][8] = part->damperRateFront[2];
    spec->dampers[0][10] = part->damperRateFront[3];
    spec->dampers[1][4] = part->damperRateRear[0];
    spec->dampers[1][6] = part->damperRateRear[1];
    spec->dampers[1][8] = part->damperRateRear[2];
    spec->dampers[1][10] = part->damperRateRear[3];
    spec->dampers[0][12] = part->droopMm[0];
    spec->dampers[1][12] = part->droopMm[1];
    spec->dampers[0][13] = part->bumpDamping[0];
    spec->dampers[1][13] = part->bumpDamping[1];
    spec->camberRaw[0] = car->settings[SETTING_CAMBER_FRONT];
    spec->camberRaw[1] = car->settings[SETTING_CAMBER_REAR];
    spec->heightLimit[0] = car->settings[SETTING_HEIGHT_FRONT];
    spec->heightLimit[1] = car->settings[SETTING_HEIGHT_REAR];
    spec->toeRaw[0] = car->settings[SETTING_TOE_FRONT];
    spec->toeRaw[1] = car->settings[SETTING_TOE_REAR];
    spec->dampers[0][0] = car->settings[SETTING_SPRING_RATE_FRONT];
    spec->dampers[1][0] = car->settings[SETTING_SPRING_RATE_REAR];
    spec->springPercent[0] = car->settings[SETTING_SPRING_PERCENT_FRONT];
    spec->springPercent[1] = car->settings[SETTING_SPRING_PERCENT_REAR];
    int step0 = part->boundFront.levels;
    spec->dampers[0][5] =
        interpolateSettingLevel(car, part->boundFront.rates[0].minimum,
            part->boundFront.rates[0].maximum, step0, car->settings[SETTING_BOUND_FRONT_0]);
    spec->dampers[0][7] =
        interpolateSettingLevel(car, part->boundFront.rates[1].minimum,
            part->boundFront.rates[1].maximum, step0, car->settings[SETTING_BOUND_FRONT_1]);
    // Front rebound follows the front bound settings, as the original does.
    int step1 = part->reboundFront.levels;
    spec->dampers[0][9] =
        interpolateSettingLevel(car, part->reboundFront.rates[0].minimum,
            part->reboundFront.rates[0].maximum, step1, car->settings[SETTING_BOUND_FRONT_0]);
    spec->dampers[0][11] =
        interpolateSettingLevel(car, part->reboundFront.rates[1].minimum,
            part->reboundFront.rates[1].maximum, step1, car->settings[SETTING_BOUND_FRONT_1]);
    int step2 = part->boundRear.levels;
    spec->dampers[1][5] =
        interpolateSettingLevel(car, part->boundRear.rates[0].minimum,
            part->boundRear.rates[0].maximum, step2, car->settings[SETTING_BOUND_REAR_0]);
    spec->dampers[1][7] =
        interpolateSettingLevel(car, part->boundRear.rates[1].minimum,
            part->boundRear.rates[1].maximum, step2, car->settings[SETTING_BOUND_REAR_1]);
    int step3 = part->reboundRear.levels;
    spec->dampers[1][9] =
        interpolateSettingLevel(car, part->reboundRear.rates[0].minimum,
            part->reboundRear.rates[0].maximum, step3, car->settings[SETTING_REBOUND_REAR_0]);
    spec->dampers[1][11] =
        interpolateSettingLevel(car, part->reboundRear.rates[1].minimum,
            part->reboundRear.rates[1].maximum, step3, car->settings[SETTING_REBOUND_REAR_1]);
    spec->dampers[0][1] =
        interpolateSettingLevel(car, part->stabilizer[0].level.minimum,
            part->stabilizer[0].level.maximum, part->stabilizer[0].levels, car->settings[SETTING_STABILIZER_FRONT]);
    spec->dampers[1][1] =
        interpolateSettingLevel(car, part->stabilizer[1].level.minimum,
            part->stabilizer[1].level.maximum, part->stabilizer[1].levels, car->settings[SETTING_STABILIZER_REAR]);
}

extern "C" void applyLsd(EntryCarSpec *car, CarEngineSpec *spec, const LsdRecord *part) {
    spec->diffCode[0] = part->axles[0].code;
    spec->diffCode[1] = part->axles[1].code;
    spec->diffInitial[0] = car->settings[SETTING_LSD_INITIAL_FRONT];
    spec->diffInitial[1] = car->settings[SETTING_LSD_INITIAL_REAR];
    spec->diffAccel[0] = car->settings[SETTING_LSD_ACCEL_FRONT];
    spec->diffAccel[1] = car->settings[SETTING_LSD_ACCEL_REAR];
    spec->diffDecel[0] = car->settings[SETTING_LSD_DECEL_FRONT];
    spec->diffDecel[1] = car->settings[SETTING_LSD_DECEL_REAR];
}

extern "C" void applyFrontTires(EntryCarSpec *car, CarEngineSpec *spec, const TireRecord *part) {
    const unsigned long *compoundKey = part->compoundKeys;
    const unsigned long *surfaceKey = part->surfaceKeys;
    TireSurfaceSpec *tire = &spec->surfaces[0];
    for (int i = 0; i < 3; ++i) {
        const TireCompoundRecord *compound = (const TireCompoundRecord *)findCarDatabaseRecord(
            car->database, PART_TABLE_TIRE_COMPOUND, *compoundKey++);
        const TireSurfaceRecord *surface = (const TireSurfaceRecord *)findCarDatabaseRecord(
            car->database, PART_TABLE_TIRE_SURFACE, *surfaceKey++);
        applyTireSurface(car, (TireSurfaceTables *)tire, compound, surface);
        ++tire;
    }
    const TireSizeRecord *size = (const TireSizeRecord *)findCarDatabaseRecord(
        car->database, PART_TABLE_TIRE_SIZE, part->sizeKey);
    spec->rimInches[0] = size->rimInches;
    spec->tireWidthStep[0] = size->widthStep;
    spec->tireAspectStep[0] = size->aspectStep;
    spec->aeroCount[0] = 4;
    spec->aeroCount[1] = 4;
}

extern "C" void applyRearTires(EntryCarSpec *car, CarEngineSpec *spec, const TireRecord *part) {
    const unsigned long *compoundKey = part->compoundKeys;
    const unsigned long *surfaceKey = part->surfaceKeys;
    TireSurfaceSpec *tire = &spec->surfaces[3];
    for (int i = 0; i < 3; ++i) {
        const TireCompoundRecord *compound = (const TireCompoundRecord *)findCarDatabaseRecord(
            car->database, PART_TABLE_TIRE_COMPOUND, *compoundKey++);
        const TireSurfaceRecord *surface = (const TireSurfaceRecord *)findCarDatabaseRecord(
            car->database, PART_TABLE_TIRE_SURFACE, *surfaceKey++);
        applyTireSurface(car, (TireSurfaceTables *)tire, compound, surface);
        ++tire;
    }
    const TireSizeRecord *size = (const TireSizeRecord *)findCarDatabaseRecord(
        car->database, PART_TABLE_TIRE_SIZE, part->sizeKey);
    spec->rimInches[1] = size->rimInches;
    spec->tireWidthStep[1] = size->widthStep;
    spec->tireAspectStep[1] = size->aspectStep;
}

extern "C" void applyTireSurface(EntryCarSpec *, TireSurfaceTables *tire, const TireCompoundRecord *compound,
                 const TireSurfaceRecord *surface) {
    tire->gripPercent = compound->gripPercent;
    tire->maxAngleDeg = compound->maxAngleDeg;
    tire->scalePercent = compound->scalePercent;
    tire->lateralCount = 8;
    tire->lateralX[0] = compound->lateralX[0];
    tire->lateralX[1] = compound->lateralX[1];
    tire->lateralX[2] = compound->lateralX[2];
    tire->lateralX[3] = compound->lateralX[3];
    tire->lateralX[4] = compound->lateralX[4];
    tire->lateralX[5] = compound->lateralX[5];
    tire->lateralX[6] = compound->lateralX[6];
    tire->lateralX[7] = compound->lateralX[7];
    tire->lateralY[0] = compound->lateralY[0];
    tire->lateralY[1] = compound->lateralY[1];
    tire->lateralY[2] = compound->lateralY[2];
    tire->lateralY[3] = compound->lateralY[3];
    tire->lateralY[4] = compound->lateralY[4];
    tire->lateralY[5] = compound->lateralY[5];
    tire->lateralY[6] = compound->lateralY[6];
    tire->lateralY[7] = compound->lateralY[7];
    tire->brakeCount = 6;
    tire->brakeX[0] = compound->brakeX[0];
    tire->brakeX[1] = compound->brakeX[1];
    tire->brakeX[2] = compound->brakeX[2];
    tire->brakeX[3] = compound->brakeX[3];
    tire->brakeX[4] = compound->brakeX[4];
    tire->brakeX[5] = compound->brakeX[5];
    tire->brakeY0[0] = compound->brakeY0[0];
    tire->brakeY0[1] = compound->brakeY0[1];
    tire->brakeY0[2] = compound->brakeY0[2];
    tire->brakeY0[3] = compound->brakeY0[3];
    tire->brakeY0[4] = compound->brakeY0[4];
    tire->brakeY0[5] = compound->brakeY0[5];
    tire->brakeY1[0] = compound->brakeY1[0];
    tire->brakeY1[1] = compound->brakeY1[1];
    tire->brakeY1[2] = compound->brakeY1[2];
    tire->brakeY1[3] = compound->brakeY1[3];
    tire->brakeY1[4] = compound->brakeY1[4];
    tire->brakeY1[5] = compound->brakeY1[5];
    tire->driveCount = 6;
    tire->driveX[0] = compound->driveX[0];
    tire->driveX[1] = compound->driveX[1];
    tire->driveX[2] = compound->driveX[2];
    tire->driveX[3] = compound->driveX[3];
    tire->driveX[4] = compound->driveX[4];
    tire->driveX[5] = compound->driveX[5];
    tire->driveY0[0] = compound->driveY0[0];
    tire->driveY0[1] = compound->driveY0[1];
    tire->driveY0[2] = compound->driveY0[2];
    tire->driveY0[3] = compound->driveY0[3];
    tire->driveY0[4] = compound->driveY0[4];
    tire->driveY0[5] = compound->driveY0[5];
    tire->driveY1[0] = compound->driveY1[0];
    tire->driveY1[1] = compound->driveY1[1];
    tire->driveY1[2] = compound->driveY1[2];
    tire->driveY1[3] = compound->driveY1[3];
    tire->driveY1[4] = compound->driveY1[4];
    tire->driveY1[5] = compound->driveY1[5];
    tire->loadCount = 4;
    tire->loadX[0] = compound->loadX[0];
    tire->loadX[1] = compound->loadX[1];
    tire->loadX[2] = compound->loadX[2];
    tire->loadX[3] = compound->loadX[3];
    tire->loadY[0] = compound->loadY[0];
    tire->loadY[1] = compound->loadY[1];
    tire->loadY[2] = compound->loadY[2];
    tire->loadY[3] = compound->loadY[3];
    tire->slipCount = 6;
    tire->slipX[0] = compound->slipX[0];
    tire->slipX[1] = compound->slipX[1];
    tire->slipX[2] = compound->slipX[2];
    tire->slipX[3] = compound->slipX[3];
    tire->slipX[4] = compound->slipX[4];
    tire->slipX[5] = compound->slipX[5];
    tire->slipY[0] = compound->slipY[0];
    tire->slipY[1] = compound->slipY[1];
    tire->slipY[2] = compound->slipY[2];
    tire->slipY[3] = compound->slipY[3];
    tire->slipY[4] = compound->slipY[4];
    tire->slipY[5] = compound->slipY[5];
    tire->surfacePercent[0] = surface->percent[0];
    tire->surfacePercent[1] = surface->percent[1];
    tire->surfacePercent[2] = surface->percent[2];
    tire->surfacePercent[3] = surface->percent[3];
    tire->surfacePercent[4] = surface->percent[4];
    tire->surfacePercent[5] = surface->percent[5];
    tire->surfacePercent[6] = surface->percent[6];
    tire->surfacePercent[7] = surface->percent[7];
    tire->surfacePercent[8] = surface->percent[8];
    tire->surfacePercent[9] = surface->percent[9];
    tire->surfacePercent[12] = surface->percent[10];
    tire->surfacePercent[13] = surface->percent[11];
    tire->surfacePercent[14] = surface->percent[12];
    tire->reserved5b[0] = 0;
    tire->reserved5b[1] = 0;
    tire->reserved5b[2] = 0;
}

extern "C" void applyLightWeight(EntryCarSpec *, CarEngineSpec *spec, const LightWeightRecord *part) {
    spec->massKg = spec->massKg * part->massPermille / 1000;
    spec->yawInertiaHundreds = spec->yawInertiaHundreds * part->inertiaPercent / 100;
}

extern "C" void applyAero(EntryCarSpec *car, CarEngineSpec *spec, const AeroRecord *part) {
    spec->massKg = spec->massKg * part->massPermille / 1000;
    spec->yawInertiaHundreds = spec->yawInertiaHundreds * part->inertiaPercent / 100;
    spec->dragPercent = part->dragPercent;
    spec->trackMm[0] = part->trackMm[0];
    spec->trackMm[1] = part->trackMm[1];
    spec->liftPercent[0] = car->settings[SETTING_DOWNFORCE_FRONT];
    spec->liftPercent[1] = car->settings[SETTING_DOWNFORCE_REAR];
    spec->wheelOffset[0] = part->wheelOffset[0];
    spec->wheelOffset[1] = part->wheelOffset[1];
    spec->bodyWidthMm = (int)part->bodyWidthMm;
    spec->bodyHeightMm = (int)part->bodyHeightMm;
    spec->frontAxleMm = (int)part->frontAxleMm;
    spec->rearAxleMm = (int)part->rearAxleMm;
    spec->camber[0] = part->camber[0];
    spec->camber[1] = part->camber[1];
    spec->dragAreaRaw = (int)(part->dragArea * 10000.0f);
}

extern "C" void applyPortPolish(EntryCarSpec *, CarEngineSpec *spec, const TorqueScaleRecord *part) {
    spec->endScaleRaw = spec->endScaleRaw * part->endPercent / 100;
    spec->startScaleRaw = spec->startScaleRaw * part->startPercent / 100;
}

extern "C" void applyEngineBalance(EntryCarSpec *, CarEngineSpec *spec, const EngineTuneRecord *part) {
    spec->rpmPoints[0] += part->curveRpmHundreds;
    spec->rpmPoints[1] += part->curveRpmHundreds;
    spec->rpmPoints[2] += part->curveRpmHundreds;
    spec->rpmPoints[3] += part->curveRpmHundreds;
    spec->rpmPoints[4] += part->curveRpmHundreds;
    spec->rpmPoints[5] += part->curveRpmHundreds;
    spec->rpmPoints[6] += part->curveRpmHundreds;
    spec->rpmPoints[7] += part->curveRpmHundreds;
    spec->rpmPoints[8] += part->curveRpmHundreds;
    spec->rpmPoints[9] += part->curveRpmHundreds;
    spec->rpmPoints[10] += part->curveRpmHundreds;
    spec->rpmPoints[11] += part->curveRpmHundreds;
    spec->rpmPoints[12] += part->curveRpmHundreds;
    spec->rpmPoints[13] += part->curveRpmHundreds;
    spec->rpmPoints[14] += part->curveRpmHundreds;
    spec->rpmPoints[15] += part->curveRpmHundreds;
    spec->redlineHundreds += part->redlineHundreds;
    spec->endScaleRaw = spec->endScaleRaw * part->endPercent / 100;
    spec->startScaleRaw = spec->startScaleRaw * part->startPercent / 100;
}

extern "C" void applyDisplacement(EntryCarSpec *, CarEngineSpec *spec, const TorqueScaleRecord *part) {
    spec->endScaleRaw = spec->endScaleRaw * part->endPercent / 100;
    spec->startScaleRaw = spec->startScaleRaw * part->startPercent / 100;
}

extern "C" void applyComputer(EntryCarSpec *, CarEngineSpec *spec, const TorqueScaleRecord *part) {
    spec->endScaleRaw = spec->endScaleRaw * part->endPercent / 100;
    spec->startScaleRaw = spec->startScaleRaw * part->startPercent / 100;
}

extern "C" void applyNaTune(EntryCarSpec *, CarEngineSpec *spec, const EngineTuneRecord *part) {
    spec->rpmPoints[0] += part->curveRpmHundreds;
    spec->rpmPoints[1] += part->curveRpmHundreds;
    spec->rpmPoints[2] += part->curveRpmHundreds;
    spec->rpmPoints[3] += part->curveRpmHundreds;
    spec->rpmPoints[4] += part->curveRpmHundreds;
    spec->rpmPoints[5] += part->curveRpmHundreds;
    spec->rpmPoints[6] += part->curveRpmHundreds;
    spec->rpmPoints[7] += part->curveRpmHundreds;
    spec->rpmPoints[8] += part->curveRpmHundreds;
    spec->rpmPoints[9] += part->curveRpmHundreds;
    spec->rpmPoints[10] += part->curveRpmHundreds;
    spec->rpmPoints[11] += part->curveRpmHundreds;
    spec->rpmPoints[12] += part->curveRpmHundreds;
    spec->rpmPoints[13] += part->curveRpmHundreds;
    spec->rpmPoints[14] += part->curveRpmHundreds;
    spec->rpmPoints[15] += part->curveRpmHundreds;
    spec->redlineHundreds += part->redlineHundreds;
    spec->endScaleRaw = spec->endScaleRaw * part->endPercent / 100;
    spec->startScaleRaw = spec->startScaleRaw * part->startPercent / 100;
}

extern "C" void applyTurbine(EntryCarSpec *car, CarEngineSpec *spec, const TurbineRecord *part) {
    spec->endScaleRaw = spec->endScaleRaw * part->endPercent / 100;
    spec->startScaleRaw = spec->startScaleRaw * part->startPercent / 100;
    spec->boostLimitTenths = part->boostLimitTenths;
    spec->redlineHundreds += part->redlineHundreds;
    spec->shiftRpmHundreds += part->shiftRpmHundreds;
    spec->boostTenths[0] = car->settings[SETTING_BOOST_0];
    spec->boostRpmHundreds[0] = car->settings[SETTING_BOOST_RPM_0];
    spec->responseTenths[0] = car->settings[SETTING_BOOST_RESPONSE_0];
    spec->boostTenths[1] = car->settings[SETTING_BOOST_1];
    spec->boostRpmHundreds[1] = car->settings[SETTING_BOOST_RPM_1];
    spec->responseTenths[1] = car->settings[SETTING_BOOST_RESPONSE_1];
}

extern "C" void applyFlywheel(EntryCarSpec *, CarEngineSpec *spec, const FlywheelRecord *part) {
    spec->flywheelRaw = spec->flywheelRaw * part->flywheelPercent / 100;
    spec->flywheelInertiaRaw = spec->flywheelInertiaRaw * part->flywheelInertiaPercent / 100;
    spec->wheelInertiaRaw[0] = spec->wheelInertiaRaw[0] * part->wheelInertiaPercent[0] / 100;
    spec->wheelInertiaRaw[1] = spec->wheelInertiaRaw[1] * part->wheelInertiaPercent[1] / 100;
}

extern "C" void applyClutch(EntryCarSpec *, CarEngineSpec *spec, const ClutchRecord *part) {
    spec->flywheelRaw = spec->flywheelRaw * part->flywheelPercent / 100;
    spec->flywheelInertiaRaw = spec->flywheelInertiaRaw * part->flywheelInertiaPercent / 100;
    spec->wheelInertiaRaw[0] = spec->wheelInertiaRaw[0] * part->wheelInertiaPercent[0] / 100;
    spec->wheelInertiaRaw[1] = spec->wheelInertiaRaw[1] * part->wheelInertiaPercent[1] / 100;
    spec->engagementByte = part->engagementByte;
}

extern "C" void applyPropellerShaft(EntryCarSpec *, CarEngineSpec *spec, const PropellerShaftRecord *part) {
    spec->flywheelRaw = spec->flywheelRaw * part->flywheelPercent / 100;
    spec->wheelInertiaRaw[0] = spec->wheelInertiaRaw[0] * part->wheelInertiaPercent[0] / 100;
    spec->wheelInertiaRaw[1] = spec->wheelInertiaRaw[1] * part->wheelInertiaPercent[1] / 100;
    spec->wheelMassRaw[0] = spec->wheelMassRaw[0] * part->wheelMassPercent[0] / 100;
    spec->wheelMassRaw[1] = spec->wheelMassRaw[1] * part->wheelMassPercent[1] / 100;
}

extern "C" void applyMuffler(EntryCarSpec *, CarEngineSpec *spec, const TorqueScaleRecord *muffler) {
    spec->endScaleRaw = spec->endScaleRaw * muffler->endPercent / 100;
    spec->startScaleRaw = spec->startScaleRaw * muffler->startPercent / 100;
}

extern "C" void applyIntercooler(EntryCarSpec *, CarEngineSpec *spec, const TorqueScaleRecord *intercooler) {
    spec->endScaleRaw = spec->endScaleRaw * intercooler->endPercent / 100;
    spec->startScaleRaw = spec->startScaleRaw * intercooler->startPercent / 100;
}

extern "C" void applyStabilityControl(EntryCarSpec *car, CarEngineSpec *spec, const StabilityControlRecord *part) {
    spec->brakeRateRaw = interpolateSettingLevel(car, part->brakeRateMin, part->brakeRateMax, part->brakeRateLevels,
                                                car->settings[SETTING_STABILITY_0]);
    spec->brakeThresholdRaw = part->brakeThreshold;
    spec->brakeCutScaleRaw = interpolateSettingLevel(car, part->brakeCutMin, part->brakeCutMax, part->brakeCutLevels,
                                                car->settings[SETTING_STABILITY_1]);
    spec->throttleRateRaw = interpolateSettingLevel(car, part->throttleRateMin, part->throttleRateMax, part->throttleRateLevels,
                                                car->settings[SETTING_STABILITY_2]);
    spec->throttleThresholdRaw = part->throttleThreshold;
    spec->throttleCutScaleRaw = interpolateSettingLevel(car, part->throttleCutMin, part->throttleCutMax, part->throttleCutLevels,
                                                car->settings[SETTING_STABILITY_3]);
    unsigned char flags = (part->brakeRateEnable & 3) | ((part->brakeCutEnable & 3) << 2);
    flags |= (part->throttleRateEnable & 3) << 4;
    flags |= (part->throttleCutEnable & 3) << 6;
    spec->driveFlags = flags;
}

extern "C" void applyTractionControl(EntryCarSpec *car, CarEngineSpec *spec, const TractionControlRecord *part) {
    spec->tractionGainRaw = part->gain;
    spec->tractionSlipSlopeRaw = part->slipSlope;
    spec->tractionSlipThresholdRaw = part->slipThreshold;
    spec->tractionGripScaleRaw = interpolateSettingLevel(car, part->minimum, part->maximum, part->levels,
                                   car->settings[SETTING_TRACTION_CONTROL]);
}

extern "C" void raceSubunitHook(void) {
}

extern "C" int interpolateSettingLevel(void *, int minimum, int maximum, int levels, int level) {
    if (levels < 2)
        return minimum;
    level -= 1;
    levels -= 1;
    return minimum + (maximum - minimum) * level / levels;
}

extern "C" unsigned long findEquipmentStageKey(EntryCarSpec *car, int table, int stage) {
    ParameterTable *header = (ParameterTable *)carDatabaseTable(car->database, table);
    int count = header->count;
    for (int i = 0; i < count; ++i) {
        const char *records = header->records;
        const CarPartRecord *part = (const CarPartRecord *)(records + header->stride * i);
        if (part->carKey == car->id && part->stage == stage)
            return part->key;
    }
    return 0;
}

unsigned long EntryCarSpec::carId() const {
    EntryCarSpec *car = const_cast<EntryCarSpec *>(this);
    const AeroRecord *body = static_cast<AeroRecord *>(findCarDatabaseRecord(
        car->database, PART_TABLE_AERO, car->keys[PART_KEY_AERO]));
    return body->modelKey;
}

int hasTurbine(EntryParts *car) {
    unsigned long key = car->keys[PART_KEY_TURBINE];
    if (!key)
        return 0;
    const TurbineRecord *turbine = static_cast<TurbineRecord *>(findCarDatabaseRecord(
        car->database, PART_TABLE_TURBINE, key));
    return turbine->boostLimitTenths != 0;
}

int hasStockTurbine(const void *parts) {
    unsigned long key = defaultEquipmentKey(parts, PART_TABLE_TURBINE);
    if (!key)
        return 0;
    EntryParts *car = (EntryParts *)parts;
    const TurbineRecord *turbine = static_cast<TurbineRecord *>(findCarDatabaseRecord(
        car->database, PART_TABLE_TURBINE, key));
    return turbine->boostLimitTenths != 0;
}

int entryEngineValue(EntryParts *car) {
    const EngineRecord *engine = static_cast<EngineRecord *>(findCarDatabaseRecord(
        car->database, PART_TABLE_ENGINE, car->keys[PART_KEY_ENGINE]));
    return engine->soundNumber;
}

int exhaustVariant(EntryParts *car) {
    int type = 0;
    if (car->keys[PART_KEY_MUFFLER]) {
        const TorqueScaleRecord *muffler = static_cast<TorqueScaleRecord *>(findCarDatabaseRecord(
            car->database, PART_TABLE_MUFFLER, car->keys[PART_KEY_MUFFLER]));
        type = muffler->stage;
    }
    if (hasTurbine(car))
        type += 4;
    return type;
}

extern "C" void applyPresetSettings(EntryCarSpec *car, const CarPresetRecord *preset) {
    car->mode = 3;
    car->settings[SETTING_FINAL_DRIVE] = preset->finalDrive;
    car->settings[SETTING_TOP_SPEED] = preset->topSpeed;
    car->settings[SETTING_LSD_INITIAL_FRONT] = preset->lsd[0].initial;
    car->settings[SETTING_LSD_ACCEL_FRONT] = preset->lsd[0].accel;
    car->settings[SETTING_LSD_DECEL_FRONT] = preset->lsd[0].decel;
    car->settings[SETTING_LSD_INITIAL_REAR] = preset->lsd[1].initial;
    car->settings[SETTING_LSD_ACCEL_REAR] = preset->lsd[1].accel;
    car->settings[SETTING_LSD_DECEL_REAR] = preset->lsd[1].decel;
    car->settings[SETTING_DOWNFORCE_FRONT] = preset->downforce[0];
    car->settings[SETTING_DOWNFORCE_REAR] = preset->downforce[1];
    car->settings[SETTING_BOUND_FRONT_0] = preset->dampers[0];
    car->settings[SETTING_BOUND_FRONT_1] = preset->dampers[1];
    car->settings[SETTING_REBOUND_FRONT_0] = preset->dampers[2];
    car->settings[SETTING_REBOUND_FRONT_1] = preset->dampers[3];
    car->settings[SETTING_BOUND_REAR_0] = preset->dampers[4];
    car->settings[SETTING_BOUND_REAR_1] = preset->dampers[5];
    car->settings[SETTING_REBOUND_REAR_0] = preset->dampers[6];
    car->settings[SETTING_REBOUND_REAR_1] = preset->dampers[7];
    car->settings[SETTING_CAMBER_FRONT] = preset->camber[0];
    car->settings[SETTING_CAMBER_REAR] = preset->camber[1];
    car->settings[SETTING_TOE_FRONT] = preset->toe[0];
    car->settings[SETTING_TOE_REAR] = preset->toe[1];
    car->settings[SETTING_STABILIZER_FRONT] = preset->stabilizer[0];
    car->settings[SETTING_STABILIZER_REAR] = preset->stabilizer[1];
    car->settings[SETTING_HEIGHT_FRONT] = preset->height[0];
    car->settings[SETTING_HEIGHT_REAR] = preset->height[1];
    car->settings[SETTING_SPRING_RATE_FRONT] = preset->springRate[0];
    car->settings[SETTING_SPRING_RATE_REAR] = preset->springRate[1];
    car->settings[SETTING_TRACTION_CONTROL] = preset->tractionControl;
    car->settings[SETTING_STABILITY_0] = preset->stability;
    car->settings[SETTING_TORQUE_SCALE] = preset->torqueScale;
}

const char *getEntryAspirationName(const void *spec) {
    void *db = (void *)((const EntryCarSpec *)spec)->database;
    const EngineRecord *engine = (const EngineRecord *)findCarDatabaseRecord(db, PART_TABLE_ENGINE, ((const unsigned long *)spec)[6]);
    return stringsTableEntryAt(((const char **)db)[2], engine->aspirationName);
}

const char *entryEngineTypeFirst(const void *spec) {
    EntryOptions *car = (EntryOptions *)spec;
    unsigned long key = car->keys[3];
    void *db = &car->tables;
    const unsigned short *engine = static_cast<unsigned short *>(findCarDatabaseRecord(db, 6, key));
    return stringsTableEntryAt(((const char **)db)[2], engine[8]);
}

const char *entryEngineTypeSecond(const void *spec) {
    EntryOptions *car = (EntryOptions *)spec;
    unsigned long key = car->keys[3];
    void *db = &car->tables;
    const unsigned short *engine = static_cast<unsigned short *>(findCarDatabaseRecord(db, 6, key));
    return stringsTableEntryAt(((const char **)db)[2], engine[9]);
}

const CarCatalogRecord *equipmentCarRecord(const void *parts) {
    const EntryCarSpec *car = static_cast<const EntryCarSpec *>(parts);
    const void *db = car->database;
    unsigned long key = car->id;
    return static_cast<CarCatalogRecord *>(findCarDatabaseRecord(db, PART_TABLE_CAR, key));
}

int equipmentCarRecordValue224(const void *parts) {
    return equipmentCarRecord(parts)->makerLogo;
}

int tunerLogoIndex(const void *parts) {
    return equipmentCarRecord(parts)->tunerLogo;
}

int equipmentCarFlags(const void *parts) {
    return equipmentCarRecord(parts)->flags;
}

const char *EntryCarSpec::modelId() const {
    void *db = (void *)database;
    int index;
    if (reinterpret_cast<int (*)(void *)>(usesHundredfoldCredits)(db))
        index = equipmentCarRecord(this)->hundredfoldModelName;
#if GT3_LOCALIZED_TEXT
    else if (reinterpret_cast<int (*)(void *)>(queryEntryLanguage)(db))
        index = equipmentCarRecord(this)->languageModelName;
#endif
    else
        index = equipmentCarRecord(this)->modelName;
    return stringsTableEntryAt(((const char **)db)[2], index);
}

const char * EntryCarSpec::specLabel() const {
    void *db = (void *)database;
    int index;
    if (reinterpret_cast<int (*)(void *)>(usesHundredfoldCredits)(db))
        index = equipmentCarRecord(this)->hundredfoldSpecLabel;
#if GT3_LOCALIZED_TEXT
    else if (reinterpret_cast<int (*)(void *)>(queryEntryLanguage)(db))
        index = equipmentCarRecord(this)->languageSpecLabel;
#endif
    else
        index = equipmentCarRecord(this)->specLabel;
    return stringsTableEntryAt(((const char **)db)[2], index);
}

const char *equipmentCarRecordString232(const EquipmentStringTables *car) {
    const CarCatalogRecord *record = equipmentCarRecord(car);
    return stringsTableEntryAt(car->names, record->resourceName);
}

const char *carMakerName(const EquipmentStringTables *car) {
    const CarCatalogRecord *record = equipmentCarRecord(car);
    return stringsTableEntryAt(car->descriptions, record->maker);
}

int equipmentVcdValue20(const EquipmentRecords *car) {
    const EntryCarSpec *spec = reinterpret_cast<const EntryCarSpec *>(car);
    return static_cast<CenterDiffRecord *>(findCarDatabaseRecord(
        spec->database, PART_TABLE_CENTER_DIFF, spec->keys[PART_KEY_CENTER_DIFF]))->driveLayout;
}

int equipmentVcdValue21(const EquipmentRecords *car) {
    const EntryCarSpec *spec = reinterpret_cast<const EntryCarSpec *>(car);
    return static_cast<CenterDiffRecord *>(findCarDatabaseRecord(
        spec->database, PART_TABLE_CENTER_DIFF, spec->keys[PART_KEY_CENTER_DIFF]))->centerDiff;
}

int equipmentGearCount(const EquipmentRecords *car) {
    const EntryCarSpec *spec = reinterpret_cast<const EntryCarSpec *>(car);
    return static_cast<TransmissionRecord *>(findCarDatabaseRecord(
        spec->database, PART_TABLE_GEARBOX, spec->keys[PART_KEY_GEARBOX]))->gearCount;
}

int hasAeroType(const EquipmentRecords *car) {
    const EntryCarSpec *spec = reinterpret_cast<const EntryCarSpec *>(car);
    return static_cast<AeroRecord *>(findCarDatabaseRecord(
        spec->database, PART_TABLE_AERO, spec->keys[PART_KEY_AERO]))->stage != 0;
}

int tireStage12(const void *car) {
    int mismatches = 0;
    if (partRecord28(car)->stage != 12)
        ++mismatches;
    if (partRecord29(car)->stage != 12)
        ++mismatches;
    if (mismatches)
        return 0;
    return 1;
}

int CarParts::category(int partId) const {
    int result = -1;
    switch (partId) {
    case 83: case 84: result = 23; break;
    case 0: case 1: result = 0; break;
    case 2: case 3: result = 1; break;
    case 4: case 5: case 6: case 7: result = 15; break;
    case 8: case 9: result = 10; break;
    case 10: case 11: case 12: result = 9; break;
    case 13: case 14: result = 8; break;
    case 15: case 16: case 17: case 18: result = 14; break;
    case 19: case 20: case 21: case 22: result = 17; break;
    case 23: case 24: case 25: result = 19; break;
    case 26: case 27: case 28: case 29: result = 4; break;
    case 30: case 31: case 32: case 33: case 34: case 35: result = 21; break;
    case 36: case 37: case 38: case 39: result = 20; break;
    case 40: case 41: case 42: case 43: result = 11; break;
    case 44: case 45: result = 7; break;
    case 46: case 47: result = 16; break;
    case 48: case 49: result = 5; break;
    case 50: case 51: case 52: case 53: result = 18; break;
    case 54: case 55: result = 22; break;
    case 56: case 57: case 58: case 59: case 60: case 61: case 62: case 63: case 64: case 65: case 66: result = 28; break;
    case 67: case 68: case 69: case 70: case 71: case 72: case 73: case 74: case 75: case 76: case 77: result = 29; break;
    case 78: case 79: case 80: case 81: case 82: result = 12; break;
    case 85: case 86: result = 13; break;
    case 87: break;
    }
    return result;
}

int equipmentGrade(const CarEquipmentState *, int part) {
    int grade = -1;
    switch (part) {
    case 87: break;
    case 0: case 2: case 4: case 8: case 10: case 13: case 15: case 19:
    case 23: case 26: case 30: case 36: case 40: case 44: case 46: case 48:
    case 50: case 54: case 56: case 67: case 78: case 83: case 85:
        grade = 0;
        break;
    case 35: case 61: case 72:
        grade = 5;
        break;
    case 62: case 73:
        grade = 6;
        break;
    case 63: case 74:
        grade = 7;
        break;
    case 64: case 75:
        grade = 8;
        break;
    case 65: case 76:
        grade = 9;
        break;
    case 66: case 77:
        grade = 12;
        break;
    case 6: case 12: case 17: case 21: case 25: case 28: case 32: case 38:
    case 42: case 52: case 58: case 69: case 80:
        grade = 2;
        break;
    case 7: case 18: case 22: case 29: case 33: case 39: case 43: case 53:
    case 59: case 70: case 81:
        grade = 3;
        break;
    case 34: case 60: case 71: case 82:
        grade = 4;
        break;
    case 1: case 3: case 5: case 9: case 11: case 14: case 16: case 20:
    case 24: case 27: case 31: case 37: case 41: case 45: case 47: case 49:
    case 51: case 55: case 57: case 68: case 79: case 84: case 86:
        grade = 1;
        break;
    }
    return grade;
}

unsigned long equipmentKey(const CarEquipmentState *car, int type) {
    int table = reinterpret_cast<const CarParts *>(car)->category(type);
    int grade = equipmentGrade(car, type);
    return findEquipmentStageKey(
        reinterpret_cast<EntryCarSpec *>(const_cast<CarEquipmentState *>(car)), table, grade);
}

unsigned long defaultEquipmentKey(const void *car, int table) {
    const EntryCarSpec *spec = static_cast<const EntryCarSpec *>(car);
    const CarCatalogRecord *rec = static_cast<CarCatalogRecord *>(
        findCarDatabaseRecord(spec->database, PART_TABLE_CAR, spec->id));
    unsigned long result = 0;
    switch (table) {
    case PART_TABLE_STABILITY_CONTROL: result = rec->parts.stabilityControl; break;
    case PART_TABLE_BRAKE: result = rec->parts.brake; break;
    case PART_TABLE_BRAKE_CONTROLLER: result = rec->parts.brakeController; break;
    case PART_TABLE_CLUTCH: result = rec->parts.clutch; break;
    case PART_TABLE_COMPUTER: result = rec->parts.computer; break;
    case PART_TABLE_DISPLACEMENT: result = rec->parts.displacement; break;
    case PART_TABLE_ENGINE_BALANCE: result = rec->parts.engineBalance; break;
    case PART_TABLE_FLYWHEEL: result = rec->parts.flywheel; break;
    case PART_TABLE_WHEEL: result = rec->parts.wheel; break;
    case PART_TABLE_GEARBOX: result = rec->parts.gearbox; break;
    case PART_TABLE_INTERCOOLER: result = rec->parts.intercooler; break;
    case PART_TABLE_LIGHT_WEIGHT: result = rec->parts.lightWeight; break;
    case PART_TABLE_LSD: result = rec->parts.lsd; break;
    case PART_TABLE_MUFFLER: result = rec->parts.muffler; break;
    case PART_TABLE_NA_TUNE: result = rec->parts.naTune; break;
    case PART_TABLE_PORT_POLISH: result = rec->parts.portPolish; break;
    case PART_TABLE_PROPELLER_SHAFT: result = rec->parts.propellerShaft; break;
    case PART_TABLE_AERO: result = rec->parts.aero; break;
    case PART_TABLE_SUSPENSION: result = rec->parts.suspension; break;
    case PART_TABLE_TRACTION_CONTROL: result = rec->parts.tractionControl; break;
    case PART_TABLE_FRONT_TIRE: result = rec->parts.frontTire; break;
    case PART_TABLE_REAR_TIRE: result = rec->parts.rearTire; break;
    case PART_TABLE_TURBINE: result = rec->parts.turbine; break;
    }
    return result;
}

const EngineRecord *partRecord6(const void *parts) {
    return static_cast<EngineRecord *>(fittedPart(parts, PART_TABLE_ENGINE, PART_KEY_ENGINE));
}

const SuspensionRecord *suspensionSettings(const void *parts) {
    return static_cast<SuspensionRecord *>(
        fittedPart(parts, PART_TABLE_SUSPENSION, PART_KEY_SUSPENSION));
}

const BrakeControllerRecord *brakeSettings(const void *parts) {
    return static_cast<BrakeControllerRecord *>(
        fittedPart(parts, PART_TABLE_BRAKE_CONTROLLER, PART_KEY_BRAKE_CONTROLLER));
}

const TransmissionRecord *gearSettings(const void *parts) {
    return static_cast<TransmissionRecord *>(
        fittedPart(parts, PART_TABLE_GEARBOX, PART_KEY_GEARBOX));
}

const CenterDiffRecord *otherSettings(const void *parts) {
    return static_cast<CenterDiffRecord *>(
        fittedPart(parts, PART_TABLE_CENTER_DIFF, PART_KEY_CENTER_DIFF));
}

const AeroRecord *aeroSettings(const void *parts) {
    return static_cast<AeroRecord *>(fittedPart(parts, PART_TABLE_AERO, PART_KEY_AERO));
}

const ChassisRecord *partRecord3(const void *parts) {
    const EntryCarSpec *car = static_cast<const EntryCarSpec *>(parts);
    const void *db = car->database;
    unsigned long key = car->keys[PART_KEY_CHASSIS];
    return static_cast<ChassisRecord *>(findCarDatabaseRecord(db, PART_TABLE_CHASSIS, key));
}

const LsdRecord *differentialSettings(const void *parts) {
    return static_cast<LsdRecord *>(fittedPart(parts, PART_TABLE_LSD, PART_KEY_LSD));
}

const StabilityControlRecord *assistSettingsA(const void *parts) {
    return static_cast<StabilityControlRecord *>(
        fittedPart(parts, PART_TABLE_STABILITY_CONTROL, PART_KEY_STABILITY_CONTROL));
}

const TractionControlRecord *assistSettingsB(const void *parts) {
    return static_cast<TractionControlRecord *>(
        fittedPart(parts, PART_TABLE_TRACTION_CONTROL, PART_KEY_TRACTION_CONTROL));
}

const BrakeRecord *partRecord0(const void *parts) {
    return static_cast<BrakeRecord *>(fittedPart(parts, PART_TABLE_BRAKE, PART_KEY_BRAKE));
}

const LightWeightRecord *partRecord4(const void *parts) {
    return static_cast<LightWeightRecord *>(
        fittedPart(parts, PART_TABLE_LIGHT_WEIGHT, PART_KEY_LIGHT_WEIGHT));
}

const TorqueScaleRecord *partRecord7(const void *parts) {
    return static_cast<TorqueScaleRecord *>(
        fittedPart(parts, PART_TABLE_PORT_POLISH, PART_KEY_PORT_POLISH));
}

const EngineTuneRecord *partRecord8(const void *parts) {
    return static_cast<EngineTuneRecord *>(
        fittedPart(parts, PART_TABLE_ENGINE_BALANCE, PART_KEY_ENGINE_BALANCE));
}

const TorqueScaleRecord *partRecord9(const void *parts) {
    return static_cast<TorqueScaleRecord *>(
        fittedPart(parts, PART_TABLE_DISPLACEMENT, PART_KEY_DISPLACEMENT));
}

const TorqueScaleRecord *partRecord10(const void *parts) {
    return static_cast<TorqueScaleRecord *>(
        fittedPart(parts, PART_TABLE_COMPUTER, PART_KEY_COMPUTER));
}

const EngineTuneRecord *partRecord11(const void *parts) {
    return static_cast<EngineTuneRecord *>(fittedPart(parts, PART_TABLE_NA_TUNE, PART_KEY_NA_TUNE));
}

const TurbineRecord *partRecord12(const void *parts) {
    return static_cast<TurbineRecord *>(fittedPart(parts, PART_TABLE_TURBINE, PART_KEY_TURBINE));
}

const FlywheelRecord *partRecord14(const void *parts) {
    return static_cast<FlywheelRecord *>(fittedPart(parts, PART_TABLE_FLYWHEEL, PART_KEY_FLYWHEEL));
}

const ClutchRecord *partRecord15(const void *parts) {
    return static_cast<ClutchRecord *>(fittedPart(parts, PART_TABLE_CLUTCH, PART_KEY_CLUTCH));
}

const PropellerShaftRecord *partRecord16(const void *parts) {
    return static_cast<PropellerShaftRecord *>(
        fittedPart(parts, PART_TABLE_PROPELLER_SHAFT, PART_KEY_PROPELLER_SHAFT));
}

const TorqueScaleRecord *partRecord19(const void *parts) {
    return static_cast<TorqueScaleRecord *>(
        fittedPart(parts, PART_TABLE_INTERCOOLER, PART_KEY_INTERCOOLER));
}

const TorqueScaleRecord *partRecord20(const void *parts) {
    return static_cast<TorqueScaleRecord *>(
        fittedPart(parts, PART_TABLE_MUFFLER, PART_KEY_MUFFLER));
}

const WheelRecord *partRecord24(const void *parts) {
    return static_cast<WheelRecord *>(fittedPart(parts, PART_TABLE_WHEEL, PART_KEY_WHEEL));
}

const TireRecord *partRecord28(const void *parts) {
    return static_cast<TireRecord *>(fittedPart(parts, PART_TABLE_FRONT_TIRE, PART_KEY_FRONT_TIRE));
}

const TireRecord *partRecord29(const void *parts) {
    return static_cast<TireRecord *>(fittedPart(parts, PART_TABLE_REAR_TIRE, PART_KEY_REAR_TIRE));
}

int partRecord28Value16(const void *parts) {
    return partRecord28(parts)->stage;
}

int partRecord29Value16(const void *parts) {
    return partRecord29(parts)->stage;
}

int brakePartType(const void *parts) {
    const BrakeRecord *record = partRecord0(parts);
    if (!record)
        return 0;
    return g_brakeTypes[record->stage];
}

int brakeControllerPartType(const void *parts) {
    const BrakeControllerRecord *record = brakeSettings(parts);
    if (!record)
        return 2;
    return g_brakeControllerTypes[record->stage];
}

int vcdPartType(const void *parts) {
    const CenterDiffRecord *record = otherSettings(parts);
    if (!record)
        return 85;
    return g_vcdTypes[record->stage];
}

int transmissionPartType(const void *parts) {
    const TransmissionRecord *record = gearSettings(parts);
    if (!record)
        return 19;
    return g_transmissionTypes[record->stage];
}

int suspensionType(const void *parts) {
    const SuspensionRecord *record = suspensionSettings(parts);
    if (!record)
        return 50;
    return g_suspensionTypes[record->stage];
}

int EntryCarSpec::firstSetting() const {
    const TireRecord *record = partRecord28(this);
    if (!record)
        return 56;
    return g_firstSettingTypes[record->stage];
}

int EntryCarSpec::secondSetting() const {
    const TireRecord *record = partRecord29(this);
    if (!record)
        return 67;
    return g_secondSettingTypes[record->stage];
}

int otherPartType(const void *parts) {
    const LsdRecord *record = differentialSettings(parts);
    if (!record)
        return 30;
    return g_otherTypes[record->stage];
}

int aeroPartType(const void *parts) {
    const AeroRecord *record = aeroSettings(parts);
    if (!record)
        return 88;
    return g_aeroTypes[record->stage];
}

int asmPartType(const void *parts) {
    const StabilityControlRecord *record = assistSettingsA(parts);
    if (!record)
        return 83;
    return g_asmTypes[record->stage];
}

int tcsPartType(const void *parts) {
    const TractionControlRecord *record = assistSettingsB(parts);
    if (!record)
        return 54;
    return g_tcsTypes[record->stage];
}

int weightReductionPartType(const void *parts) {
    const LightWeightRecord *record = partRecord4(parts);
    if (!record)
        return 26;
    return g_weightReductionTypes[record->stage];
}

int portPolishPartType(const void *parts) {
    const TorqueScaleRecord *record = partRecord7(parts);
    if (!record)
        return 44;
    return g_portPolishTypes[record->stage];
}

int engineBalancePartType(const void *parts) {
    const EngineTuneRecord *record = partRecord8(parts);
    if (!record)
        return 13;
    return g_engineBalanceTypes[record->stage];
}

int displacementPartType(const void *parts) {
    const TorqueScaleRecord *record = partRecord9(parts);
    if (!record)
        return 10;
    return g_displacementTypes[record->stage];
}

int computerPartType(const void *parts) {
    const TorqueScaleRecord *record = partRecord10(parts);
    if (!record)
        return 8;
    return g_computerTypes[record->stage];
}

int naTunePartType(const void *parts) {
    const EngineTuneRecord *record = partRecord11(parts);
    if (!record)
        return 40;
    return g_naTuneTypes[record->stage];
}

int turbinePartType(const void *parts) {
    const TurbineRecord *record = partRecord12(parts);
    if (!record)
        return 78;
    return g_turbineTypes[record->stage];
}

int flywheelPartType(const void *parts) {
    const FlywheelRecord *record = partRecord14(parts);
    if (!record)
        return 15;
    return g_flywheelTypes[record->stage];
}

int clutchPartType(const void *parts) {
    const ClutchRecord *record = partRecord15(parts);
    if (!record)
        return 4;
    return g_clutchTypes[record->stage];
}

int propellerShaftPartType(const void *parts) {
    switch (equipmentVcdValue20(static_cast<const EquipmentRecords *>(parts))) {
    case 1:
    case 3:
    case 4:
        return 88;
    }
    const PropellerShaftRecord *record = partRecord16(parts);
    if (!record)
        return 46;
    return g_shaftTypes[record->stage];
}

int intercoolerPartType(const void *parts) {
    if (!hasStockTurbine(parts))
        return 88;
    const TorqueScaleRecord *record = partRecord19(parts);
    if (!record)
        return 23;
    return g_intercoolerTypes[record->stage];
}

int mufflerPartType(const void *parts) {
    const TorqueScaleRecord *record = partRecord20(parts);
    if (!record)
        return 36;
    return g_mufflerTypes[record->stage];
}

const char *getEntryDriveTypeName(const void *spec) {
    switch (equipmentVcdValue20((const EquipmentRecords *)spec)) {
    case 0: return "FR";
    case 1: return "FF";
    case 2: return "4WD";
    case 3: return "MR";
    case 4: return "RR";
    default: return 0;
    }
}

#if GT3_CONVERTED_UNITS
int carWheelBase(const void *parts) {
    return partRecord3(parts)->wheelBaseMm;
}

int entryEnginePower(const void *parts) {
    const EngineRecord *engine = partRecord6(parts);
    return static_cast<int>(raceUnits.power(engine->power));
}

const char *enginePowerRpmLabel(const EquipmentStringTables *car) {
    const EngineRecord *record = partRecord6(car);
    return stringsTableEntryAt(car->descriptions, record->powerRpmLabel);
}

int entryEngineTorque(const void *parts) {
    const EngineRecord *engine = partRecord6(parts);
    return static_cast<int>(raceUnits.torque(engine->torque));
}

const char *engineTorqueRpmLabel(const EquipmentStringTables *car) {
    const EngineRecord *record = partRecord6(car);
    return stringsTableEntryAt(car->descriptions, record->torqueRpmLabel);
}

const char *engineDisplacementLabel(const EquipmentStringTables *car) {
    const EngineRecord *record = partRecord6(car);
    return stringsTableEntryAt(car->names, record->displacementLabel);
}

int carLength(const void *parts) {
    return partRecord3(parts)->lengthMm;
}

int carHeight(const void *parts) {
    return partRecord3(parts)->heightMm;
}

int carWidth(const void *parts) {
    return aeroSettings(parts)->widthMm;
}
#endif

const char *partCategoryName(const CarParts *parts, int partId) {
    const char *label = "no text";
    switch (parts->category(partId)) {
    case PART_TABLE_BRAKE: label = DatabasePartsTranslations[0]; break;
    case PART_TABLE_BRAKE_CONTROLLER: label = DatabasePartsTranslations[2]; break;
    case PART_TABLE_LIGHT_WEIGHT: label = DatabasePartsTranslations[23]; break;
    case PART_TABLE_AERO: label = DatabasePartsTranslations[44]; break;
    case PART_TABLE_PORT_POLISH: label = DatabasePartsTranslations[41]; break;
    case PART_TABLE_ENGINE_BALANCE: label = DatabasePartsTranslations[11]; break;
    case PART_TABLE_DISPLACEMENT: label = DatabasePartsTranslations[10]; break;
    case PART_TABLE_COMPUTER: label = DatabasePartsTranslations[7]; break;
    case PART_TABLE_NA_TUNE: label = DatabasePartsTranslations[37]; break;
    case PART_TABLE_TURBINE: label = DatabasePartsTranslations[63]; break;
    case PART_TABLE_FLYWHEEL: label = DatabasePartsTranslations[12]; break;
    case PART_TABLE_CLUTCH: label = DatabasePartsTranslations[3]; break;
    case PART_TABLE_PROPELLER_SHAFT: label = DatabasePartsTranslations[42]; break;
    case PART_TABLE_GEARBOX: label = DatabasePartsTranslations[16]; break;
    case PART_TABLE_SUSPENSION: label = DatabasePartsTranslations[45]; break;
    case PART_TABLE_INTERCOOLER: label = DatabasePartsTranslations[20]; break;
    case PART_TABLE_MUFFLER: label = DatabasePartsTranslations[33]; break;
    case PART_TABLE_LSD: label = DatabasePartsTranslations[27]; break;
    case PART_TABLE_TRACTION_CONTROL: label = DatabasePartsTranslations[49]; break;
    case PART_TABLE_STABILITY_CONTROL: label = DatabasePartsTranslations[68]; break;
    case PART_TABLE_FRONT_TIRE:
    case PART_TABLE_REAR_TIRE:
        label = DatabasePartsTranslations[50];
        break;
    case -1:
    case PART_TABLE_WHEEL:
    case PART_TABLE_TIRE_SIZE:
    case PART_TABLE_TIRE_SURFACE:
    case PART_TABLE_TIRE_COMPOUND:
        label = "error text";
        break;
    }
    return label;
}

const char *alternateTuningPartLabel(int partId) {
#if !GT3_LOCALIZED_TEXT
    return g_alternatePartLabels[partId];
#else
    return DatabasePartsTranslations[g_alternatePartLabelIndices[partId]];
#endif
}

const char *tuningPartLabel(int partId) {
#if !GT3_LOCALIZED_TEXT
    return g_partLabels[partId];
#else
    return DatabasePartsTranslations[g_partLabelIndices[partId]];
#endif
}

const char *susBKitName(const void *parts) {
    return tuningPartLabel(brakePartType(parts));
}

const char *susBBalanceName(const void *parts) {
    return tuningPartLabel(brakeControllerPartType(parts));
}

const char *drvClutchName(const void *parts) {
    return tuningPartLabel(clutchPartType(parts));
}

const char *engComputerName(const void *parts) {
    return tuningPartLabel(computerPartType(parts));
}

const char *engDisplacementName(const void *parts) {
    return tuningPartLabel(displacementPartType(parts));
}

const char *engEngineBalanceName(const void *parts) {
    return tuningPartLabel(engineBalancePartType(parts));
}

const char *drvFlyName(const void *parts) {
    return tuningPartLabel(flywheelPartType(parts));
}

const char *drvMissionName(const void *parts) {
    return tuningPartLabel(transmissionPartType(parts));
}

const char *engInterCoolerName(const void *parts) {
    if (intercoolerPartType(parts) == 88)
        return DatabasePartsTranslations[75];
    return tuningPartLabel(intercoolerPartType(parts));
}

const char *othWeightRName(const void *parts) {
    return tuningPartLabel(weightReductionPartType(parts));
}

const char *drvLsdName(const void *parts) {
    return tuningPartLabel(otherPartType(parts));
}

const char *engMufflerName(const void *parts) {
    return tuningPartLabel(mufflerPartType(parts));
}

const char *engNaTuneName(const void *parts) {
    return tuningPartLabel(naTunePartType(parts));
}

const char *engPortPolishName(const void *parts) {
    return tuningPartLabel(portPolishPartType(parts));
}

const char *drvShaftName(const void *parts) {
    if (propellerShaftPartType(parts) == 88)
        return DatabasePartsTranslations[75];
    return tuningPartLabel(propellerShaftPartType(parts));
}

const char *aeroName(const void *parts) {
    return tuningPartLabel(aeroPartType(parts));
}

const char *susSKitName(const void *parts) {
    return tuningPartLabel(suspensionType(parts));
}

const char *othTcsSName(const void *parts) {
    return tuningPartLabel(tcsPartType(parts));
}

const char *firstSettingName(const EntryCarSpec *car) {
    return tuningPartLabel(car->firstSetting());
}

const char *secondSettingName(const EntryCarSpec *car) {
    return tuningPartLabel(car->secondSetting());
}

const char *engTurbineName(const void *parts) {
    int type;
    if (!hasStockTurbine(parts)) {
        type = turbinePartType(parts);
        if (type == 78)
            return DatabasePartsTranslations[79];
    } else {
        type = turbinePartType(parts);
    }
    return tuningPartLabel(type);
}

const char *othAsmSName(const void *parts) {
    return tuningPartLabel(asmPartType(parts));
}

const char *othVcdSName(const void *parts) {
    return tuningPartLabel(vcdPartType(parts));
}

int isEquipmentCategory(const void *, int table) {
    switch (table) {
    case PART_TABLE_BRAKE_CONTROLLER:
    case PART_TABLE_STEERING:
    case PART_TABLE_TURBINE:
    case PART_TABLE_TRACTION_CONTROL:
    case PART_TABLE_STABILITY_CONTROL:
        return 1;
    default:
        return 0;
    }
}

int acceptsDefaultEquipment(const CarEquipmentState *, int type) {
    switch (type) {
    case PART_TABLE_LIGHT_WEIGHT:
    case PART_TABLE_PORT_POLISH:
    case PART_TABLE_ENGINE_BALANCE:
    case PART_TABLE_DISPLACEMENT:
    case PART_TABLE_COMPUTER:
    case PART_TABLE_NA_TUNE:
    case PART_TABLE_FLYWHEEL:
    case PART_TABLE_PROPELLER_SHAFT:
    case PART_TABLE_INTERCOOLER:
    case PART_TABLE_MUFFLER:
    case PART_TABLE_WHEEL:
        return 1;
    }
    return 0;
}

unsigned long resolveEquipment(const CarEquipmentState *car, int part) {
    unsigned long key = equipmentKey(car, part);
    int grade = equipmentGrade(car, part);
    int type = ((const CarParts *)car)->category(part);
    if (!key) key = defaultEquipmentKey(car, type);
    if (!key && !grade) acceptsDefaultEquipment(car, type);
    return key;
}

void installCarPart(void *equipment, int part) {
    EntryCarSpec *car = (EntryCarSpec *)equipment;
    int type = ((const CarParts *)equipment)->category(part);
    unsigned long key = resolveEquipment((const CarEquipmentState *)equipment, part);
    switch (type) {
    case PART_TABLE_BRAKE: car->keys[PART_KEY_BRAKE] = key; break;
    case PART_TABLE_BRAKE_CONTROLLER:
        car->keys[PART_KEY_BRAKE_CONTROLLER] = key;
        resetBrakeControllerSettings(car);
        break;
    case PART_TABLE_CHASSIS: car->keys[PART_KEY_CHASSIS] = key; break;
    case PART_TABLE_LIGHT_WEIGHT: car->keys[PART_KEY_LIGHT_WEIGHT] = key; break;
    case PART_TABLE_AERO:
        car->keys[PART_KEY_AERO] = key;
        resetAeroDownforceSettings(car);
        break;
    case PART_TABLE_ENGINE: car->keys[PART_KEY_ENGINE] = key; break;
    case PART_TABLE_PORT_POLISH: car->keys[PART_KEY_PORT_POLISH] = key; break;
    case PART_TABLE_ENGINE_BALANCE: car->keys[PART_KEY_ENGINE_BALANCE] = key; break;
    case PART_TABLE_DISPLACEMENT: car->keys[PART_KEY_DISPLACEMENT] = key; break;
    case PART_TABLE_COMPUTER: car->keys[PART_KEY_COMPUTER] = key; break;
    // NA tuning and turbo kits are mutually exclusive.
    case PART_TABLE_NA_TUNE:
        car->keys[PART_KEY_TURBINE] = defaultEquipmentKey(car, PART_TABLE_TURBINE);
        loadTurbineDefaultSettings(car);
        car->keys[PART_KEY_NA_TUNE] = key;
        break;
    case PART_TABLE_TURBINE:
        car->keys[PART_KEY_NA_TUNE] = defaultEquipmentKey(car, PART_TABLE_NA_TUNE);
        car->keys[PART_KEY_TURBINE] = key;
        loadTurbineDefaultSettings(car);
        break;
    case PART_TABLE_CENTER_DIFF:
        car->keys[PART_KEY_CENTER_DIFF] = key;
        resetCenterDiffSettings(car);
        break;
    case PART_TABLE_FLYWHEEL: car->keys[PART_KEY_FLYWHEEL] = key; break;
    case PART_TABLE_CLUTCH: car->keys[PART_KEY_CLUTCH] = key; break;
    case PART_TABLE_PROPELLER_SHAFT: car->keys[PART_KEY_PROPELLER_SHAFT] = key; break;
    case PART_TABLE_GEARBOX:
        car->keys[PART_KEY_GEARBOX] = key;
        loadGearboxSettings(car);
        recalculateGears(car);
        break;
    case PART_TABLE_SUSPENSION:
        car->keys[PART_KEY_SUSPENSION] = key;
        loadSuspensionDefaultSettings(car);
        break;
    case PART_TABLE_INTERCOOLER: car->keys[PART_KEY_INTERCOOLER] = key; break;
    case PART_TABLE_MUFFLER: car->keys[PART_KEY_MUFFLER] = key; break;
    case PART_TABLE_LSD:
        car->keys[PART_KEY_LSD] = key;
        loadLsdDefaultSettings(car);
        break;
    case PART_TABLE_TRACTION_CONTROL:
        car->keys[PART_KEY_TRACTION_CONTROL] = key;
        loadTractionControlDefaultSettings(car);
        break;
    case PART_TABLE_STABILITY_CONTROL:
        car->keys[PART_KEY_STABILITY_CONTROL] = key;
        loadStabilityControlDefaultSettings(car);
        break;
    case PART_TABLE_FRONT_TIRE: car->keys[PART_KEY_FRONT_TIRE] = key; break;
    case PART_TABLE_REAR_TIRE: car->keys[PART_KEY_REAR_TIRE] = key; break;
    }
}

int partRecord6Scaled69(const void *parts) {
    return partRecord6(parts)->redlineHundreds * 100;
}

int partRecord6Scaled70(const void *parts) {
    return partRecord6(parts)->shiftRpmHundreds * 100;
}

extern "C" int clampEntrySetting(EntryCarSpec *, int lowest, int value, int highest) {
    int clamped = lowest > value ? lowest : value;
    return highest < clamped ? highest : clamped;
}

void EntryCarSpec::setColorId(unsigned int colorId) {
    color = colorId;
    if (colorId != ~0u)
        colorIndex = g_carColorDatabase.findColorIndex(carId(), colorId);
}

int EntryCarSpec::setColorIndex(int index) {
    colorIndex = index;
    color = g_carColorDatabase.getColorId(carId(), index);
    return color != ~0u;
}

const char *queryEquipmentValueA(const EntryCarSpec *spec) {
    int index = equipmentCarRecordValue224(spec);
    return makerLogoNames[index];
}

const char *queryEquipmentValueB(const EntryCarSpec *spec) {
    int index = tunerLogoIndex(spec);
    return tunerLogoNames[index];
}

int EntryCarSpec::hasOverride() const {
    if (keys[PART_KEY_WHEEL])
        return 0;
    return 1;
}

int EntryCarSpec::defaultSetting() const {
    const WheelRecord *wheel = partRecord24(this);
    if (!wheel)
        return 0;
    const ParameterFiles *files = reinterpret_cast<const ParameterFiles *>(database);
    return reinterpret_cast<int>(stringsTableEntryAt(files->names, wheel->name));
}

int hasStockEquipment(const EntryCarSpec *car) {
    const CarCatalogRecord *record = static_cast<CarCatalogRecord *>(
        findCarDatabaseRecord(car->database, PART_TABLE_CAR, car->id));
    if (!record) return 0;
    int changed = 0;
    if (car->keys[PART_KEY_BRAKE] != record->parts.brake) changed = 1;
    if (car->keys[PART_KEY_BRAKE_CONTROLLER] != record->parts.brakeController) ++changed;
    if (car->keys[PART_KEY_CHASSIS] != record->parts.chassis) ++changed;
    if (car->keys[PART_KEY_ENGINE] != record->parts.engine) ++changed;
    if (car->keys[PART_KEY_CENTER_DIFF] != record->parts.centerDiff) ++changed;
    if (car->keys[PART_KEY_GEARBOX] != record->parts.gearbox) ++changed;
    if (car->keys[PART_KEY_SUSPENSION] != record->parts.suspension) ++changed;
    if (car->keys[PART_KEY_LSD] != record->parts.lsd) ++changed;
    // Tires and wheels do not count.
    if (car->keys[PART_KEY_STEERING] != record->parts.steering) ++changed;
    if (car->keys[PART_KEY_LIGHT_WEIGHT] != record->parts.lightWeight) ++changed;
    if (car->keys[PART_KEY_AERO] != record->parts.aero) ++changed;
    if (car->keys[PART_KEY_PORT_POLISH] != record->parts.portPolish) ++changed;
    if (car->keys[PART_KEY_ENGINE_BALANCE] != record->parts.engineBalance) ++changed;
    if (car->keys[PART_KEY_DISPLACEMENT] != record->parts.displacement) ++changed;
    if (car->keys[PART_KEY_COMPUTER] != record->parts.computer) ++changed;
    if (car->keys[PART_KEY_NA_TUNE] != record->parts.naTune) ++changed;
    if (car->keys[PART_KEY_TURBINE] != record->parts.turbine) ++changed;
    if (car->keys[PART_KEY_FLYWHEEL] != record->parts.flywheel) ++changed;
    if (car->keys[PART_KEY_CLUTCH] != record->parts.clutch) ++changed;
    if (car->keys[PART_KEY_PROPELLER_SHAFT] != record->parts.propellerShaft) ++changed;
    if (car->keys[PART_KEY_MUFFLER] != record->parts.muffler) ++changed;
    if (car->keys[PART_KEY_INTERCOOLER] != record->parts.intercooler) ++changed;
    if (car->keys[PART_KEY_STABILITY_CONTROL] != record->parts.stabilityControl) ++changed;
    if (car->keys[PART_KEY_TRACTION_CONTROL] != record->parts.tractionControl) ++changed;
    if (changed > 0) return 0;
    return 1;
}

int failsStockRegulation(const EntryCarSpec *car) {
    if (!hasStockEquipment(car)) return 1;
    int changed = 0;
    if (brakePartType(car) != 0) ++changed;
    if (brakeControllerPartType(car) != 2) ++changed;
    if (vcdPartType(car) != 85) ++changed;
    if (transmissionPartType(car) != 19) ++changed;
    if (suspensionType(car) != 50) ++changed;
    if (otherPartType(car) != 30) ++changed;
    if (weightReductionPartType(car) != 26) ++changed;
    if (aeroPartType(car) != 48) ++changed;
    if (portPolishPartType(car) != 44) ++changed;
    if (engineBalancePartType(car) != 13) ++changed;
    if (displacementPartType(car) != 10) ++changed;
    if (computerPartType(car) != 8) ++changed;
    if (naTunePartType(car) != 40) ++changed;
    if (turbinePartType(car) != 78) ++changed;
    if (flywheelPartType(car) != 15) ++changed;
    if (clutchPartType(car) != 4) ++changed;
    if (propellerShaftPartType(car) != 46) {
        switch (equipmentVcdValue20((const EquipmentRecords *)car)) {
        case 1: case 3: case 4: break;
        default: ++changed; break;
        }
    }
    if (mufflerPartType(car) != 36) ++changed;
    if (intercoolerPartType(car) != 23 && hasStockTurbine(car)) ++changed;
    if (asmPartType(car) != 83) ++changed;
    if (tcsPartType(car) != 54) ++changed;
    return changed > 0;
}

int tireStage10(const void *car) {
    int mismatches = 0;
    unsigned stage = partRecord28(car)->stage;
    if (stage != 10)
        ++mismatches;
    stage = partRecord29(car)->stage;
    if (stage != 10)
        ++mismatches;
    if (mismatches)
        return 0;
    return 1;
}

int tireStage11(const void *car) {
    int mismatches = 0;
    unsigned stage = partRecord28(car)->stage;
    if (stage != 11)
        ++mismatches;
    stage = partRecord29(car)->stage;
    if (stage != 11)
        ++mismatches;
    if (mismatches)
        return 0;
    return 1;
}

int tireStagesThrough12(const void *car) {
    int mismatches = 0;
    unsigned stage = partRecord28(car)->stage;
    if (stage > 12)
        ++mismatches;
    stage = partRecord29(car)->stage;
    if (stage > 12)
        ++mismatches;
    if (mismatches)
        return 0;
    return 1;
}

int EntryCarSpec::settingMode() const {
    int mismatches = 0;
    unsigned stage = partRecord28(this)->stage;
    if (stage < 13 || stage > 24)
        ++mismatches;
    stage = partRecord29(this)->stage;
    if (stage < 13 || stage > 24)
        ++mismatches;
    if (mismatches)
        return 0;
    return 1;
}

int setTireStage(EntryParts *car, int stage) {
    unsigned long front = findEquipmentStageKey(car, PART_TABLE_FRONT_TIRE, stage);
    if (!front)
        return 0;
    unsigned long rear = findEquipmentStageKey(car, PART_TABLE_REAR_TIRE, stage);
    if (!rear)
        return 0;
    car->keys[PART_KEY_FRONT_TIRE] = front;
    car->keys[PART_KEY_REAR_TIRE] = rear;
    return 1;
}

int ensureTireStage12(EntryParts *car) {
    if (tireStage12(car))
        return 1;
    partRecord28(car);
    return setTireStage(car, 12);
}

int ensureTireStage10(EntryParts *car) {
    if (tireStage10(car))
        return 1;
    partRecord28(car);
    return setTireStage(car, 10);
}

int ensureTireStage11(EntryParts *car) {
    if (tireStage11(car))
        return 1;
    partRecord28(car);
    return setTireStage(car, 11);
}

int selectUpperTireStage(EntryCarSpec *car) {
    if (car->settingMode())
        return 1;
    int stage = partRecord28(car)->stage;
    switch (stage) {
    case 0: stage = upperTireBank + 0; break;
    case 1: stage = upperTireBank + 1; break;
    case 2: stage = upperTireBank + 2; break;
    case 3: stage = upperTireBank + 3; break;
    case 4: stage = upperTireBank + 4; break;
    case 5: stage = upperTireBank + 5; break;
    case 6: stage = upperTireBank + 6; break;
    case 7: stage = upperTireBank + 7; break;
    case 8: stage = upperTireBank + 8; break;
    case 9: stage = upperTireBank + 9; break;
    case 11: stage = upperTireBank + 11; break;
    case 10: stage = upperTireBank + 10; break;
    default: return 0;
    }
    return setTireStage((EntryParts *)car, stage) != 0;
}

int selectLowerTireStage(EntryCarSpec *car) {
    if (tireStagesThrough12(car))
        return 1;
    int stage = partRecord28(car)->stage;
    switch (stage) {
    case upperTireBank + 0: stage = 0; break;
    case upperTireBank + 1: stage = 1; break;
    case upperTireBank + 2: stage = 2; break;
    case upperTireBank + 3: stage = 3; break;
    case upperTireBank + 4: stage = 4; break;
    case upperTireBank + 5: stage = 5; break;
    case upperTireBank + 6: stage = 6; break;
    case upperTireBank + 7: stage = 7; break;
    case upperTireBank + 8: stage = 8; break;
    case upperTireBank + 9: stage = 9; break;
    case upperTireBank + 10: stage = 10; break;
    case upperTireBank + 11: stage = 11; break;
    default: return 0;
    }
    return setTireStage((EntryParts *)car, stage) != 0;
}

unsigned char *writeSavedEquipment(const SavedEquipment *equipment, unsigned char *dest) {
    copyBytes(dest, equipment, sizeof(*equipment));
    return dest + sizeof(*equipment);
}

const unsigned char *readSavedEquipment(SavedEquipment *equipment, const unsigned char *src) {
    copyBytes(equipment, src, sizeof(*equipment));
    return src + sizeof(*equipment);
}

void recalculateGears(EntryCarSpec *car) {
    if (gearSettings(car)->ratiosFollowSpeed) {
        short ratios[8];
        CarEngineSpec spec;
        buildEntryCarEngineSpec(car, &spec);
        spec.calculateRatios(car->settings[SETTING_TOP_SPEED] * 10, ratios, 1);
        for (int i = 0; i < 8; ++i) car->settings[SETTING_GEAR_RATIOS + i] = ratios[i];
    }
}

#if GT3_REGION_HIDDEN_CARS
int equipmentHiddenByRegion(const void *car) {
    return hiddenByRegion(equipmentCarRecord(car)->hiddenRegions);
}
#endif

extern const VirtualSlot equipmentDispatch[] = {
    { -464, 0, reinterpret_cast<void (*)()>(rtti_tf_CarEquipments) },
    { -464, 0, reinterpret_cast<void (*)()>(destroyCarEquipments) },
};

extern const char carEquipmentsTypeName[] __attribute__((aligned(8))) = "13CarEquipments";

extern "C" const CarEquipmentsBaseInfo carEquipmentsBases[2] = {
    { rtti_ti_CarSaveEquipments, 0x40000000u },
    { rtti_ti_CarDataBase, 0x400001d0u },
};

#include "equipment_construction_deferred.h"
