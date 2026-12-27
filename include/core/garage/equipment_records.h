#ifndef CORE_GARAGE_EQUIPMENT_RECORDS_H
#define CORE_GARAGE_EQUIPMENT_RECORDS_H

#include "core/garage/car_part_records.h"
#include "core/garage/equipment_string_tables.h"
#include "gt3/edition.h"

// The database record of a car and of each part it carries. All but the first and the chassis
// return 0 where the car has no such part.
const CarCatalogRecord *equipmentCarRecord(const void *parts);
const BrakeRecord *partRecord0(const void *parts);
const BrakeControllerRecord *brakeSettings(const void *parts);
const ChassisRecord *partRecord3(const void *parts);
const LightWeightRecord *partRecord4(const void *parts);
const AeroRecord *aeroSettings(const void *parts);
const EngineRecord *partRecord6(const void *parts);
const TorqueScaleRecord *partRecord7(const void *parts);  // port polish
const EngineTuneRecord *partRecord8(const void *parts);   // engine balance
const TorqueScaleRecord *partRecord9(const void *parts);  // displacement
const TorqueScaleRecord *partRecord10(const void *parts); // computer
const EngineTuneRecord *partRecord11(const void *parts);  // naturally aspirated tuning
const TurbineRecord *partRecord12(const void *parts);
const CenterDiffRecord *otherSettings(const void *parts);
const FlywheelRecord *partRecord14(const void *parts);
const ClutchRecord *partRecord15(const void *parts);
const PropellerShaftRecord *partRecord16(const void *parts);
const TransmissionRecord *gearSettings(const void *parts);
const SuspensionRecord *suspensionSettings(const void *parts);
const TorqueScaleRecord *partRecord19(const void *parts); // intercooler
const TorqueScaleRecord *partRecord20(const void *parts); // muffler
const LsdRecord *differentialSettings(const void *parts);
const TractionControlRecord *assistSettingsB(const void *parts);
const StabilityControlRecord *assistSettingsA(const void *parts);
const WheelRecord *partRecord24(const void *parts);
const TireRecord *partRecord28(const void *parts);        // front
const TireRecord *partRecord29(const void *parts);        // rear

extern const char *engineDisplacementLabel(const EquipmentStringTables *spec);
extern const char *enginePowerRpmLabel(const EquipmentStringTables *spec);
extern const char *engineTorqueRpmLabel(const EquipmentStringTables *spec);
extern int carLength(const void *spec);
extern int carHeight(const void *spec);
extern int carWheelBase(const void *spec);
extern int carWidth(const void *spec);
extern int entryEnginePower(const void *spec);
extern int entryEngineTorque(const void *spec);

// The Japanese build reads the records in place and prints PS and kgm; the later releases go
// through accessors and print the units the player chose.
#if !GT3_CONVERTED_UNITS
#define FORMAT_DISPLACEMENT(out, entry) \
    const GarageCarParts *car = reinterpret_cast<const GarageCarParts *>(entry); \
    pdistd::sprintf(out, "%s", stringsTableEntryAt(car->parts.names, partRecord6(&car->parts)->displacementLabel))
#define CAR_LENGTH_MM(spec) partRecord3(spec)->lengthMm
#define CAR_HEIGHT_MM(spec) partRecord3(spec)->heightMm
#define CAR_WHEEL_BASE_MM(spec) partRecord3(spec)->wheelBaseMm
#define CAR_WIDTH_MM(spec) aeroSettings(spec)->widthMm
#define FORMAT_SPEC_POWER_BODY(out) \
    const GarageCarParts *car = reinterpret_cast<const GarageCarParts *>(getSession()->currentCar); \
    const void *spec = &car->parts; \
    if (partRecord6(spec)->power == 0) { \
        strcpy(out, " "); \
    } else { \
        pdistd::sprintf(out, "%dps/%s", \
            partRecord6(spec)->power, \
            stringsTableEntryAt(car->parts.descriptions, partRecord6(spec)->powerRpmLabel)); \
    }
#define FORMAT_POWER(out, power) \
    pdistd::sprintf(out, "%d", power)
#define FORMAT_ENTRY_POWER(out, power, rpm) \
    pdistd::sprintf(out, "%dps/%drpm", power, rpm)
#define FORMAT_SHOWROOM_POWER(out, power, rpm) FORMAT_ENTRY_POWER(out, power, rpm)
#define FORMAT_SPEC_TORQUE_BODY(out) \
    const GarageCarParts *car = reinterpret_cast<const GarageCarParts *>(getSession()->currentCar); \
    const void *spec = &car->parts; \
    if (partRecord6(spec)->torque == 0) { \
        strcpy(out, " "); \
    } else { \
        formatTextBuffer(out, "%.2tkgm/%s", \
            partRecord6(spec)->torque, \
            stringsTableEntryAt(car->parts.descriptions, partRecord6(spec)->torqueRpmLabel)); \
    }
#define FORMAT_SHOWROOM_TORQUE(out, torque, rpm) \
    pdistd::sprintf(out, "%.1fkgm/%drpm", (double)((float)(torque) * 0.1f), rpm)
#else
#define FORMAT_DISPLACEMENT(out, entry) \
    const void *spec = reinterpret_cast<const unsigned char *>(entry) + 0x10; \
    pdistd::sprintf(out, "%s", engineDisplacementLabel(reinterpret_cast<const EquipmentStringTables *>(spec)))
#define CAR_LENGTH_MM(spec) carLength(spec)
#define CAR_HEIGHT_MM(spec) carHeight(spec)
#define CAR_WHEEL_BASE_MM(spec) carWheelBase(spec)
#define CAR_WIDTH_MM(spec) carWidth(spec)
#define FORMAT_SPEC_POWER_BODY(out) \
    void *spec = focusedCarSpec(); \
    if (entryEnginePower(spec) == 0) { \
        strcpy(out, " "); \
    } else { \
        pdistd::sprintf(out, "%d%s/%s", \
            entryEnginePower(spec), \
            raceUnits.powerLabel(), \
            enginePowerRpmLabel(reinterpret_cast<const EquipmentStringTables *>(spec))); \
    }
#define FORMAT_POWER(out, power) \
    const char *unit = raceUnits.powerLabel(); \
    pdistd::sprintf(out, "%d %s", power, unit)
#define FORMAT_ENTRY_POWER(out, power, rpm) \
    pdistd::sprintf(out, "%d%s/%drpm", power, raceUnits.powerLabel(), rpm)
#define FORMAT_SHOWROOM_POWER(out, power, rpm) \
    const char *unit = raceUnits.powerLabel(); \
    pdistd::sprintf(out, "%d%s/%drpm", power, unit, rpm)
#define FORMAT_SPEC_TORQUE_BODY(out) \
    void *spec = focusedCarSpec(); \
    if (entryEngineTorque(spec) == 0) { \
        strcpy(out, " "); \
    } else { \
        formatTextBuffer(out, "%.2t%s/%s", \
            entryEngineTorque(spec), \
            raceUnits.torqueLabel(), \
            engineTorqueRpmLabel(reinterpret_cast<const EquipmentStringTables *>(spec))); \
    }
#define FORMAT_SHOWROOM_TORQUE(out, torque, rpm) \
    pdistd::sprintf(out, "%.1f%s/%drpm", (double)((float)(torque) * 0.1f), raceUnits.torqueLabel(), rpm)
#endif

#endif
