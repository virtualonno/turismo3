#include <string.h>
#include "core/garage/tuning_garage.h"
#include "core/menu/records_menu_arg.h"
#include "core/menu/operator_base.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#include "core/garage/reguration_result_value.h"
#include "core/menu/operator_list.h"
#include "core/menu/button_cell_type.h"
#include "core/menu/smart_index_double_range.h"
#include "core/menu/tuning_car.h"
#include "core/garage/car_information_flags.h"

RegurationResult checkRegulations(unsigned long key, void *parts);

extern "C" unsigned long carDatabaseKey(const char *name);
extern int passesRegulations(const int *results);
extern int suspensionType(const void *parts);
extern int otherPartType(const void *parts);

// Takes one end of a range, before the record is looked up again for the other.
inline int limit(int value) {
    return value;
}

int applyTuningSettings(char *car) {
    char *raceName = getSession()->raceName;
    if (strcmp(raceName, "") == 0) {
        return 1;
    }
    RegurationResult result = checkRegulations(carDatabaseKey(raceName), car + 16);
    return passesRegulations(result.flags);
}

bool hasComputerNormal() { return ownsTuningPart(PART_COMPUTER_OFF); }

bool hasComputerSports() { return ownsTuningPart(PART_COMPUTER_ON); }

bool hasMufflerNormal() { return ownsTuningPart(PART_MUFFLER_NORMAL); }

bool hasMufflerSports() { return ownsTuningPart(PART_MUFFLER_SPORTS); }

bool hasMufflerSemiRacing() { return ownsTuningPart(PART_MUFFLER_SEMI_RACING); }

bool hasMufflerRacing() { return ownsTuningPart(PART_MUFFLER_RACING); }

bool hasTurbineOff() { return ownsTuningPart(PART_TURBINE_OFF); }

bool hasTurbineStage1() { return ownsTuningPart(PART_TURBINE_STAGE1); }

bool hasTurbineStage2() { return ownsTuningPart(PART_TURBINE_STAGE2); }

bool hasTurbineStage3() { return ownsTuningPart(PART_TURBINE_STAGE3); }

bool hasTurbineStage4() { return ownsTuningPart(PART_TURBINE_STAGE4); }

bool hasTuningPart23() { return ownsTuningPart(PART_INTERCOOLER_NORMAL); }

bool hasTuningPart24() { return ownsTuningPart(PART_INTERCOOLER_SPORTS); }

bool hasClutchNormal() { return ownsTuningPart(PART_INTERCOOLER_RACING); }

bool hasIntercoolerNormal() { return ownsTuningPart(PART_NA_TUNE_OFF); }

bool hasIntercoolerSports() { return ownsTuningPart(PART_NA_TUNE_STAGE1); }

bool hasIntercoolerRacing() { return ownsTuningPart(PART_NA_TUNE_STAGE2); }

bool hasSuspensionNormal() { return ownsTuningPart(PART_NA_TUNE_STAGE3); }

bool hasNaTuneStage1() { return ownsTuningPart(PART_SUSPENSION_NORMAL); }

bool hasNaTuneStage2() { return ownsTuningPart(PART_SUSPENSION_SPORTS); }

bool hasNaTuneStage3() { return ownsTuningPart(PART_SUSPENSION_SEMI_RACING); }

bool hasTuningPart53() { return ownsTuningPart(PART_SUSPENSION_RACING); }

bool hasTuningPart2() { return ownsTuningPart(PART_BRAKE_CONTROLLER_OFF); }

bool hasTuningPart3() { return ownsTuningPart(PART_BRAKE_CONTROLLER_ON); }

bool hasTuningPart0() { return ownsTuningPart(PART_BRAKE_NORMAL); }

bool hasTuningPart1() { return ownsTuningPart(PART_BRAKE_RACING); }

bool hasTuningPart19() { return ownsTuningPart(PART_TRANSMISSION_NORMAL); }

extern "C" {

int ownsTransmissionClose()
{
    TuningCar *car = selectedTuningCar();
    if (!car)
        return 0;
    return reinterpret_cast<const CarInformationFlags *>(car->parts)->test(PART_TRANSMISSION_CLOSE) != 0;
}

}

bool ownsTransmissionSuperClose() { return ownsTuningPart(PART_TRANSMISSION_SUPER_CLOSE); }

bool ownsTransmissionVariable() { return ownsTuningPart(PART_TRANSMISSION_VARIABLE); }

bool ownsClutchNormal() { return ownsTuningPart(PART_CLUTCH_NORMAL); }

bool ownsClutchBig() { return ownsTuningPart(PART_CLUTCH_BIG); }

bool ownsClutchTwin() { return ownsTuningPart(PART_CLUTCH_TWIN); }

bool ownsClutchTriple() { return ownsTuningPart(PART_CLUTCH_TRIPLE); }

bool ownsFlywheelNormal() { return ownsTuningPart(PART_FLYWHEEL_NORMAL); }

bool ownsFlywheelLight() { return ownsTuningPart(PART_FLYWHEEL_LIGHT); }

bool ownsFlywheelCrMo() { return ownsTuningPart(PART_FLYWHEEL_CRMO); }

bool ownsFlywheelLightCrMo() { return ownsTuningPart(PART_FLYWHEEL_LIGHT_CRMO); }

bool ownsLsdNormal() { return ownsTuningPart(PART_LSD_NORMAL); }

bool ownsLsd2Way() { return ownsTuningPart(PART_LSD_2WAY); }

bool ownsLsd15Way() { return ownsTuningPart(PART_LSD_15WAY); }

bool ownsLsd1Way() { return ownsTuningPart(PART_LSD_1WAY); }

bool ownsLsdVariable() { return ownsTuningPart(PART_LSD_VARIABLE); }

bool ownsLsdYawControl() { return ownsTuningPart(PART_LSD_YAW_CONTROL); }

bool ownsPropellerShaftNormal() { return ownsTuningPart(PART_PROPELLER_SHAFT_NORMAL); }

bool ownsPropellerShaftOn() { return ownsTuningPart(PART_PROPELLER_SHAFT_ON); }

bool ownsTireNormal() { return ownsTuningPart(PART_FRONT_TIRE_NORMAL); }

bool ownsTireControl() { return ownsTuningPart(PART_FRONT_TIRE_CONTROL); }

bool ownsTireSports() { return ownsTuningPart(PART_FRONT_TIRE_SPORTS); }

bool ownsTireSuperHard() { return ownsTuningPart(PART_FRONT_TIRE_SUPER_HARD); }

bool ownsTireHard() { return ownsTuningPart(PART_FRONT_TIRE_HARD); }

bool ownsTireMediumHard() { return ownsTuningPart(PART_FRONT_TIRE_MEDIUM_HARD); }

bool ownsTireMedium() { return ownsTuningPart(PART_FRONT_TIRE_MEDIUM); }

bool ownsTireMediumSoft() { return ownsTuningPart(PART_FRONT_TIRE_MEDIUM_SOFT); }

bool ownsTireSoft() { return ownsTuningPart(PART_FRONT_TIRE_SOFT); }

bool ownsTireSuperSoft() { return ownsTuningPart(PART_FRONT_TIRE_SUPER_SOFT); }

bool ownsYawControlOff() { return ownsTuningPart(PART_LSD_NORMAL); }

bool ownsYawControlOn() { return ownsTuningPart(PART_LSD_YAW_CONTROL); }

bool ownsStabilityControlOff() { return ownsTuningPart(PART_STABILITY_CONTROL_OFF); }

bool ownsStabilityControlOn() { return ownsTuningPart(PART_STABILITY_CONTROL_ON); }

bool ownsTractionControlOff() { return ownsTuningPart(PART_TRACTION_CONTROL_OFF); }

bool ownsTractionControlOn() { return ownsTuningPart(PART_TRACTION_CONTROL_ON); }

bool ownsCenterDiffOff() { return ownsTuningPart(PART_CENTER_DIFF_OFF); }

bool ownsCenterDiffOn() { return ownsTuningPart(PART_CENTER_DIFF_ON); }

bool checkSuspensionRange33() {
    TuningCar *car = selectedTuningCar();
    if (!car)
        return false;
    if (limit(suspensionSettings(car->parts)->springRate[0].minimum) ==
            limit(suspensionSettings(car->parts)->springRate[0].maximum) &&
        limit(suspensionSettings(car->parts)->springRate[1].minimum) ==
            limit(suspensionSettings(car->parts)->springRate[1].maximum))
        return false;
    return true;
}

bool checkSuspensionLimits() {
    TuningCar *car = selectedTuningCar();
    if (!car)
        return false;
    if (limit(suspensionSettings(car->parts)->heightLimit[0].minimum) ==
            limit(suspensionSettings(car->parts)->heightLimit[0].maximum) &&
        limit(suspensionSettings(car->parts)->heightLimit[1].minimum) ==
            limit(suspensionSettings(car->parts)->heightLimit[1].maximum))
        return false;
    return true;
}

bool checkSuspensionType() {
    TuningCar *car = selectedTuningCar();
    if (!car)
        return false;
    if (suspensionType(car->parts) == PART_SUSPENSION_NORMAL ||
        suspensionType(car->parts) == PART_SUSPENSION_RACING)
        return false;
    return true;
}

bool checkSuspensionType53() {
    TuningCar *car = selectedTuningCar();
    if (!car)
        return false;
    return suspensionType(car->parts) == PART_SUSPENSION_RACING;
}

bool checkSuspensionRange17() {
    TuningCar *car = selectedTuningCar();
    if (!car)
        return false;
    if (limit(suspensionSettings(car->parts)->camber[0].minimum) ==
            limit(suspensionSettings(car->parts)->camber[0].maximum) &&
        limit(suspensionSettings(car->parts)->camber[1].minimum) ==
            limit(suspensionSettings(car->parts)->camber[1].maximum))
        return false;
    return true;
}

bool checkSuspensionRange23() {
    TuningCar *car = selectedTuningCar();
    if (!car)
        return false;
    if (limit(suspensionSettings(car->parts)->toe[0].minimum) ==
            limit(suspensionSettings(car->parts)->toe[0].maximum) &&
        limit(suspensionSettings(car->parts)->toe[1].minimum) ==
            limit(suspensionSettings(car->parts)->toe[1].maximum))
        return false;
    return true;
}

bool checkSuspensionMode() {
    TuningCar *car = selectedTuningCar();
    if (!car)
        return false;
    if (suspensionSettings(car->parts)->stabilizer[0].levels == 1 &&
        suspensionSettings(car->parts)->stabilizer[1].levels == 1)
        return false;
    return true;
}

bool checkBrakeMode() {
    TuningCar *car = selectedTuningCar();
    if (!car)
        return false;
    if (brakeSettings(car->parts)->frontLevels == 1 &&
        brakeSettings(car->parts)->rearLevels == 1)
        return false;
    return true;
}

bool checkDifferentialRange19() {
    TuningCar *car = selectedTuningCar();
    if (!car)
        return false;
    if (limit(differentialSettings(car->parts)->axles[0].initial.minimum) ==
            limit(differentialSettings(car->parts)->axles[0].initial.maximum) &&
        limit(differentialSettings(car->parts)->axles[1].initial.minimum) ==
            limit(differentialSettings(car->parts)->axles[1].initial.maximum))
        return false;
    return true;
}

bool checkDifferentialRange22() {
    TuningCar *car = selectedTuningCar();
    if (!car)
        return false;
    if (limit(differentialSettings(car->parts)->axles[0].accel.minimum) ==
            limit(differentialSettings(car->parts)->axles[0].accel.maximum) &&
        limit(differentialSettings(car->parts)->axles[1].accel.minimum) ==
            limit(differentialSettings(car->parts)->axles[1].accel.maximum))
        return false;
    return true;
}

bool checkDifferentialRange25() {
    TuningCar *car = selectedTuningCar();
    if (!car)
        return false;
    if (limit(differentialSettings(car->parts)->axles[0].decel.minimum) ==
            limit(differentialSettings(car->parts)->axles[0].decel.maximum) &&
        limit(differentialSettings(car->parts)->axles[1].decel.minimum) ==
            limit(differentialSettings(car->parts)->axles[1].decel.maximum))
        return false;
    return true;
}

bool checkGearRange() {
    TuningCar *car = selectedTuningCar();
    if (!car)
        return false;
    int first = gearSettings(car->parts)->minFinalDrive;
    return first != gearSettings(car->parts)->maxFinalDrive;
}

bool checkAeroRange() {
    TuningCar *car = selectedTuningCar();
    if (!car)
        return false;
    if (limit(aeroSettings(car->parts)->frontMin) ==
            limit(aeroSettings(car->parts)->frontMax) &&
        limit(aeroSettings(car->parts)->rearMin) ==
            limit(aeroSettings(car->parts)->rearMax))
        return false;
    return true;
}

bool checkOtherType35() {
    TuningCar *car = selectedTuningCar();
    if (!car)
        return false;
    return otherPartType(car->parts) == PART_LSD_YAW_CONTROL;
}

bool checkAssistA() {
    TuningCar *car = selectedTuningCar();
    if (!car)
        return false;
    return assistSettingsA(car->parts)->brakeRateLevels != 1;
}

bool checkAssistB() {
    TuningCar *car = selectedTuningCar();
    if (!car)
        return false;
    return assistSettingsB(car->parts)->levels != 1;
}

bool checkOtherRange() {
    TuningCar *car = selectedTuningCar();
    if (!car)
        return false;
    int first = otherSettings(car->parts)->minimum;
    return first != otherSettings(car->parts)->maximum;
}

// Page callbacks in suspension, brake, drivetrain and miscellaneous table order.
bool canAdjustSuspensionRange33() { return checkSuspensionRange33(); }

bool canAdjustSuspensionLimits() { return checkSuspensionLimits(); }

bool canAdjustSuspensionType() { return checkSuspensionType(); }

bool canAdjustSuspensionType53() { return checkSuspensionType53(); }

bool canAdjustSuspensionRange17() { return checkSuspensionRange17(); }

bool canAdjustSuspensionRange23() { return checkSuspensionRange23(); }

bool canAdjustSuspensionMode() { return checkSuspensionMode(); }

bool canAdjustBrakeMode() { return checkBrakeMode(); }

bool canAdjustDifferentialRange19() { return checkDifferentialRange19(); }

bool canAdjustDifferentialRange22() { return checkDifferentialRange22(); }

bool canAdjustDifferentialRange25() { return checkDifferentialRange25(); }

bool canAdjustGearRange() { return checkGearRange(); }

bool canAdjustAeroRange() { return checkAeroRange(); }

bool canAdjustOtherType35() { return checkOtherType35(); }

bool canAdjustAssistA() { return checkAssistA(); }

bool canAdjustAssistB() { return checkAssistB(); }

bool canAdjustOtherRange() { return checkOtherRange(); }

namespace gt2k_menu {

// Whether the car being tuned has the part, or allows the setting, behind each choice of a page.
typedef bool (*TuningCheck)();

struct TuningPageEntry {
    const char *name;
    const TuningCheck *checks;
    int count;
    TuningPageEntry(const char *n, const TuningCheck *c, int size) : name(n), checks(c), count(size) {}
};

static const TuningCheck mufflerChecks[4] = {
    hasMufflerNormal, hasMufflerSports, hasMufflerSemiRacing, hasMufflerRacing,
};
static const TuningCheck turbineChecks[5] = {
    hasTurbineOff, hasTurbineStage1, hasTurbineStage2, hasTurbineStage3, hasTurbineStage4,
};
static const TuningCheck intercoolerChecks[3] = {
    hasTuningPart23, hasTuningPart24, hasClutchNormal,
};
static const TuningCheck naturalAspirationChecks[4] = {
    hasIntercoolerNormal, hasIntercoolerSports, hasIntercoolerRacing, hasSuspensionNormal,
};
static const TuningCheck suspensionKitChecks[4] = {
    hasNaTuneStage1, hasNaTuneStage2, hasNaTuneStage3, hasTuningPart53,
};
static const TuningCheck transmissionChecks[4] = {
    hasTuningPart19, reinterpret_cast<TuningCheck>(ownsTransmissionClose), ownsTransmissionSuperClose, ownsTransmissionVariable,
};
static const TuningCheck clutchChecks[4] = { ownsClutchNormal, ownsClutchBig, ownsClutchTwin, ownsClutchTriple };
static const TuningCheck flywheelChecks[4] = { ownsFlywheelNormal, ownsFlywheelLight, ownsFlywheelCrMo, ownsFlywheelLightCrMo };
static const TuningCheck lsdChecks[6] = {
    ownsLsdNormal, ownsLsd1Way, ownsLsd15Way, ownsLsd2Way, ownsLsdVariable, ownsLsdYawControl,
};
static const TuningCheck frontTireChecks[10] = {
    ownsTireNormal, ownsTireControl, ownsTireSports, ownsTireSuperHard, ownsTireHard, ownsTireMediumHard, ownsTireMedium,
    ownsTireMediumSoft, ownsTireSoft, ownsTireSuperSoft,
};
static const TuningCheck rearTireChecks[10] = {
    ownsTireNormal, ownsTireControl, ownsTireSports, ownsTireSuperHard, ownsTireHard, ownsTireMediumHard, ownsTireMedium,
    ownsTireMediumSoft, ownsTireSoft, ownsTireSuperSoft,
};
static const TuningCheck suspensionAdjustChecks[8] = {
    canAdjustSuspensionRange33, canAdjustSuspensionLimits, canAdjustSuspensionType,
    canAdjustSuspensionType53, canAdjustSuspensionType53, canAdjustSuspensionRange17,
    canAdjustSuspensionRange23, canAdjustSuspensionMode,
};
static const TuningCheck driveAdjustChecks[4] = {
    canAdjustDifferentialRange19, canAdjustDifferentialRange22, canAdjustDifferentialRange25,
    canAdjustGearRange,
};
static const TuningCheck otherAdjustChecks[5] = {
    canAdjustAeroRange, canAdjustOtherType35, canAdjustAssistA, canAdjustAssistB,
    canAdjustOtherRange,
};
static const TuningCheck computerChecks[2] = { hasComputerNormal, hasComputerSports };
static const TuningCheck brakeKitChecks[2] = { hasTuningPart0, hasTuningPart1 };
static const TuningCheck brakeBalanceChecks[2] = { hasTuningPart2, hasTuningPart3 };
static const TuningCheck propellerShaftChecks[2] = { ownsPropellerShaftNormal, ownsPropellerShaftOn };
static const TuningCheck yawControlChecks[2] = { ownsYawControlOff, ownsYawControlOn };
static const TuningCheck stabilityChecks[2] = { ownsStabilityControlOff, ownsStabilityControlOn };
static const TuningCheck tractionControlChecks[2] = { ownsTractionControlOff, ownsTractionControlOn };
static const TuningCheck centerDiffChecks[2] = { ownsCenterDiffOff, ownsCenterDiffOn };
static const TuningCheck brakeAdjustChecks[1] = { canAdjustBrakeMode };

TuningPageEntry g_settingEvents[23] = {
    TuningPageEntry("chg/change_brk_balance", brakeBalanceChecks, 2),
    TuningPageEntry("chg/change_brk_kit", brakeKitChecks, 2),
    TuningPageEntry("chg/change_drv_clutch", clutchChecks, 4),
    TuningPageEntry("chg/change_drv_flywheel", flywheelChecks, 4),
    TuningPageEntry("chg/change_drv_lsd", lsdChecks, 6),
    TuningPageEntry("chg/change_drv_mission", transmissionChecks, 4),
    TuningPageEntry("chg/change_drv_shaft", propellerShaftChecks, 2),
    TuningPageEntry("chg/change_eng_computer", computerChecks, 2),
    TuningPageEntry("chg/change_eng_muffler", mufflerChecks, 4),
    TuningPageEntry("chg/change_eng_na", naturalAspirationChecks, 4),
    TuningPageEntry("chg/change_oth_asm", stabilityChecks, 2),
    TuningPageEntry("chg/change_oth_aycc", yawControlChecks, 2),
    TuningPageEntry("chg/change_oth_tcsc", tractionControlChecks, 2),
    TuningPageEntry("chg/change_oth_vcdc", centerDiffChecks, 2),
    TuningPageEntry("chg/change_sus_kit", suspensionKitChecks, 4),
    TuningPageEntry("chg/change_tir_front", frontTireChecks, 10),
    TuningPageEntry("chg/change_tir_rear", rearTireChecks, 10),
    TuningPageEntry("chg/change_trb_inter", intercoolerChecks, 3),
    TuningPageEntry("chg/change_trb_turbine", turbineChecks, 5),
    TuningPageEntry("set/adjast_brk", brakeAdjustChecks, 1),
    TuningPageEntry("set/adjast_drv", driveAdjustChecks, 4),
    TuningPageEntry("set/adjast_oth", otherAdjustChecks, 5),
    TuningPageEntry("set/adjast_sus", suspensionAdjustChecks, 8),
};
int g_settingEventCount = 23;

} // namespace gt2k_menu


