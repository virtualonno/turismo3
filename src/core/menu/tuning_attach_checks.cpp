#include "core/menu/operator_base.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#include "core/garage/reguration_result.h"
#include "core/menu/operator_list.h"
#include "core/menu/button_list_types.h"
#include "core/menu/smart_index_double_range.h"
#include "core/menu/gear_chart.h"
#include "core/menu/records_menu_arg.h"
#include "gt3/edition.h"
#include "core/menu/tuning_callbacks.h"
#include "core/menu/widget_record.h"
#include "core/race/race_entry.h"
#include "core/menu/tuning_car.h"
#include "core/menu/tuning_page.h"
#include "core/system/audio_rpc.h"
#include "core/system/pdistd_print_format.h"
#include "core/garage/car_information_flags.h"
#include "core/menu/setting_control.h"
#include "core/menu/slider.h"
#include "core/menu/steering_item.h"
#include "core/race/race_units.h"
#include "core/menu/setting_control_type.h"

extern int brakePartType(const void *parts);
extern int brakeControllerPartType(const void *parts);
extern int vcdPartType(const void *parts);
extern int transmissionPartType(const void *parts);
extern int suspensionType(const void *parts);
extern int otherPartType(const void *parts);
extern int asmPartType(const void *parts);
extern int tcsPartType(const void *parts);
extern int computerPartType(const void *parts);
extern int naTunePartType(const void *parts);
extern int turbinePartType(const void *parts);
extern int flywheelPartType(const void *parts);
extern int clutchPartType(const void *parts);
extern int propellerShaftPartType(const void *parts);
extern int intercoolerPartType(const void *parts);
extern int mufflerPartType(const void *parts);
extern int formatTextBuffer(char *dst, const char *format, ...);
extern const char *SettingTranslations[5];
extern bool checkAeroRange();
extern bool checkBrakeMode();
extern bool checkDifferentialRange19();
extern bool checkDifferentialRange22();
extern bool checkDifferentialRange25();
extern bool checkOtherRange();
extern bool checkOtherType35();
extern bool checkSuspensionLimits();
extern bool checkSuspensionMode();
extern bool checkSuspensionRange17();
extern bool checkSuspensionRange23();
extern bool checkSuspensionRange33();
extern bool checkSuspensionType();
extern bool checkSuspensionType53();

// Japan v1.01 spells the front unit in the format, so the unit still passed goes unused.
#if !GT3_CONVERTED_UNITS
#define FRONT_SPRING_RATE_FORMAT "%.1tkgf/mm"
#else
#define FRONT_SPRING_RATE_FORMAT "%.1t%s"
#endif

extern bool checkAssistA();
extern bool checkAssistB();

inline int gearCount(TuningCar *car) {
    return gearSettings(car->parts)->gearCount;
}

extern const char *susBKitName(const void *parts);
extern const char *susBBalanceName(const void *parts);
extern const char *drvClutchName(const void *parts);
extern const char *engComputerName(const void *parts);
extern const char *engDisplacementName(const void *parts);
extern const char *engEngineBalanceName(const void *parts);
extern const char *drvFlyName(const void *parts);
extern const char *drvMissionName(const void *parts);
extern const char *engInterCoolerName(const void *parts);
extern const char *othWeightRName(const void *parts);
extern const char *drvLsdName(const void *parts);
extern const char *engMufflerName(const void *parts);
extern const char *engNaTuneName(const void *parts);
extern const char *engPortPolishName(const void *parts);
extern const char *drvShaftName(const void *parts);
extern const char *susSKitName(const void *parts);
extern const char *othTcsSName(const void *parts);
extern const char *engTurbineName(const void *parts);
extern const char *othAsmSName(const void *parts);
extern const char *othVcdSName(const void *parts);
extern const char *tuningPartLabel(int partId);
extern void *savedGarageSelectedCar(unsigned int status);
struct RaceDatabaseView;
extern int selectRace(RaceDatabaseView *db, unsigned long key);
extern const char *alternateTuningPartLabel(int partId);
extern const char *firstSettingName(const EntryCarSpec *car);
extern const char *secondSettingName(const EntryCarSpec *car);

struct RaceDbRecord {
    unsigned char header[0x1d2];
    unsigned char raceType;
};

struct TuningSettingTarget {
    unsigned char controlBase[0xe50];
    EntryCarSpec spec;
};

extern bool checkGearRange();
extern int hasStockTurbine(const void *parts);
struct GarageCarEntry;
extern void carEntryPower(GarageCarEntry *entry, int *power, int *rpm);

struct RaceDbScope {
    unsigned char header[0x18];
    RaceDbRecord *record;
    unsigned char tail[0x14];

    RaceDbScope() __asm__("__12RaceDataBase");
    ~RaceDbScope() __asm__("_$_12RaceDataBase");
    int select(unsigned long key) { return selectRace(reinterpret_cast<RaceDatabaseView *>(this), key); }
};

namespace gt2k_menu {

// The button list of each page level the control has open, inside its PageManager.
struct SettingPageLists {
    unsigned char controlBase[0xdc8];
    int depth;
    Object *roots[2];
    ButtonList *pages[2];
};

} // namespace gt2k_menu

void springRateF(char *context, char *out) {
    if (selectedTuningCar() && checkSuspensionRange33()) {
        formatTextBuffer(out, FRONT_SPRING_RATE_FORMAT,
            tunedCar(context)->settings[SETTING_SPRING_RATE_FRONT], SettingTranslations[0]);
    } else {
        strcpy(out, "----");
    }
}

void springRateR(char *context, char *out) {
    if (selectedTuningCar() && checkSuspensionRange33()) {
        formatTextBuffer(out, "%.1t%s", tunedCar(context)->settings[SETTING_SPRING_RATE_REAR],
            SettingTranslations[0]);
    } else {
        strcpy(out, "----");
    }
}

void springHeightF(char *context, char *out) {
    if (selectedTuningCar() && checkSuspensionLimits()) {
        formatTextBuffer(out, "%t%s", tunedCar(context)->settings[SETTING_HEIGHT_FRONT],
            SettingTranslations[1]);
    } else {
        strcpy(out, "----");
    }
}

void springHeightR(char *context, char *out) {
    if (selectedTuningCar() && checkSuspensionLimits()) {
        formatTextBuffer(out, "%t%s", tunedCar(context)->settings[SETTING_HEIGHT_REAR],
            SettingTranslations[1]);
    } else {
        strcpy(out, "----");
    }
}

void springCamberF(char *context, char *out) {
    if (selectedTuningCar() && checkSuspensionRange17()) {
        formatTextBuffer(out, "%.1t%s", tunedCar(context)->settings[SETTING_CAMBER_FRONT],
            SettingTranslations[3]);
    } else {
        strcpy(out, "----");
    }
}

void springCamberR(char *context, char *out) {
    if (selectedTuningCar() && checkSuspensionRange17()) {
        formatTextBuffer(out, "%.1t%s", tunedCar(context)->settings[SETTING_CAMBER_REAR],
            SettingTranslations[3]);
    } else {
        strcpy(out, "----");
    }
}

void springToeF(char *context, char *out) {
    if (selectedTuningCar() && checkSuspensionRange23()) {
        formatTextBuffer(out, "%.1t%s", (tunedCar(context)->settings[SETTING_TOE_FRONT] - 128) * 5,
            SettingTranslations[3]);
    } else {
        strcpy(out, "----");
    }
}

void springToeR(char *context, char *out) {
    if (selectedTuningCar() && checkSuspensionRange23()) {
        formatTextBuffer(out, "%.1t%s", (tunedCar(context)->settings[SETTING_TOE_REAR] - 128) * 5,
            SettingTranslations[3]);
    } else {
        strcpy(out, "----");
    }
}

void springStabilizerF(char *context, char *out) {
    if (selectedTuningCar() && checkSuspensionMode()) {
        formatTextBuffer(out, "%s %d", SettingTranslations[2],
            tunedCar(context)->settings[SETTING_STABILIZER_FRONT]);
    } else {
        strcpy(out, "----");
    }
}

void springStabilizerR(char *context, char *out) {
    if (selectedTuningCar() && checkSuspensionMode()) {
        formatTextBuffer(out, "%s %d", SettingTranslations[2],
            tunedCar(context)->settings[SETTING_STABILIZER_REAR]);
    } else {
        strcpy(out, "----");
    }
}

void springBrakeF(char *context, char *out) {
    if (selectedTuningCar() && checkBrakeMode()) {
        formatTextBuffer(out, "%s %d", SettingTranslations[2],
            tunedCar(context)->settings[SETTING_BRAKE_FRONT]);
    } else {
        strcpy(out, "----");
    }
}

void springBrakeR(char *context, char *out) {
    if (selectedTuningCar() && checkBrakeMode()) {
        formatTextBuffer(out, "%s %d", SettingTranslations[2],
            tunedCar(context)->settings[SETTING_BRAKE_REAR]);
    } else {
        strcpy(out, "----");
    }
}

void lsdIntF(char *context, char *out) {
    if (selectedTuningCar() && checkDifferentialRange19()) {
        formatTextBuffer(out, "%d", tunedCar(context)->settings[SETTING_LSD_INITIAL_FRONT], "");
    } else {
        strcpy(out, "----");
    }
}

void lsdIntR(char *context, char *out) {
    if (selectedTuningCar() && checkDifferentialRange19()) {
        EntryCarSpec *parts = tunedCar(context);
        if (otherPartType(parts) == 35) {
            pdistd::sprintf(out, "%d", 0);
        } else {
            formatTextBuffer(out, "%d", parts->settings[SETTING_LSD_INITIAL_REAR], "");
        }
    } else {
        strcpy(out, "----");
    }
}

void lsdAclF(char *context, char *out) {
    if (selectedTuningCar() && checkDifferentialRange22()) {
        formatTextBuffer(out, "%d", tunedCar(context)->settings[SETTING_LSD_ACCEL_FRONT], "");
    } else {
        strcpy(out, "----");
    }
}

void lsdAclR(char *context, char *out) {
    if (selectedTuningCar() && checkDifferentialRange22()) {
        formatTextBuffer(out, "%d", tunedCar(context)->settings[SETTING_LSD_ACCEL_REAR], "");
    } else {
        strcpy(out, "----");
    }
}

void lsdDecF(char *context, char *out) {
    if (selectedTuningCar() && checkDifferentialRange25()) {
        formatTextBuffer(out, "%d", tunedCar(context)->settings[SETTING_LSD_DECEL_FRONT], "");
    } else {
        strcpy(out, "----");
    }
}

void lsdDecR(char *context, char *out) {
    if (selectedTuningCar() && checkDifferentialRange25()) {
        formatTextBuffer(out, "%d", tunedCar(context)->settings[SETTING_LSD_DECEL_REAR], "");
    } else {
        strcpy(out, "----");
    }
}

void springDamperF(char *context, char *out) {
    if (selectedTuningCar() && checkSuspensionType()) {
        formatTextBuffer(out, "%s %d", SettingTranslations[2],
            tunedCar(context)->settings[SETTING_BOUND_FRONT_0]);
    } else {
        strcpy(out, "----");
    }
}

void springDamperR(char *context, char *out) {
    if (selectedTuningCar() && checkSuspensionType()) {
        formatTextBuffer(out, "%s %d", SettingTranslations[2],
            tunedCar(context)->settings[SETTING_BOUND_REAR_0]);
    } else {
        strcpy(out, "----");
    }
}

void springBoundF(char *context, char *out) {
    if (selectedTuningCar() && checkSuspensionType53()) {
        formatTextBuffer(out, "%s %d", SettingTranslations[2],
            tunedCar(context)->settings[SETTING_BOUND_FRONT_0]);
    } else {
        strcpy(out, "----");
    }
}

void springBoundR(char *context, char *out) {
    if (selectedTuningCar() && checkSuspensionType53()) {
        formatTextBuffer(out, "%s %d", SettingTranslations[2],
            tunedCar(context)->settings[SETTING_BOUND_REAR_0]);
    } else {
        strcpy(out, "----");
    }
}

void springReboundF(char *context, char *out) {
    if (selectedTuningCar() && checkSuspensionType53()) {
        formatTextBuffer(out, "%s %d", SettingTranslations[2],
            tunedCar(context)->settings[SETTING_REBOUND_FRONT_0]);
    } else {
        strcpy(out, "----");
    }
}

void springReboundR(char *context, char *out) {
    if (selectedTuningCar() && checkSuspensionType53()) {
        formatTextBuffer(out, "%s %d", SettingTranslations[2],
            tunedCar(context)->settings[SETTING_REBOUND_REAR_0]);
    } else {
        strcpy(out, "----");
    }
}

inline void formatGearRatio(char *context, char *out, int index, int setting) {
    TuningCar *car = selectedTuningCar();
    if (car && (index == 0 ? gearCount(car) >= 0 :
                index == 1 ? gearCount(car) > 0 : gearCount(car) >= index)) {
        formatTextBuffer(out, "%1.3t", tunedCar(context)->settings[setting]);
        return;
    }
    strcpy(out, "----");
}

void gearRatioReverse(char *context, char *out) {
    formatGearRatio(context, out, 0, SETTING_GEAR_RATIOS);
}

void gearRatio1(char *context, char *out) {
    formatGearRatio(context, out, 1, SETTING_GEAR_RATIOS + 1);
}

void gearRatio2(char *context, char *out) {
    formatGearRatio(context, out, 2, SETTING_GEAR_RATIOS + 2);
}

void gearRatio3(char *context, char *out) {
    formatGearRatio(context, out, 3, SETTING_GEAR_RATIOS + 3);
}

void gearRatio4(char *context, char *out) {
    formatGearRatio(context, out, 4, SETTING_GEAR_RATIOS + 4);
}

void gearRatio5(char *context, char *out) {
    formatGearRatio(context, out, 5, SETTING_GEAR_RATIOS + 5);
}

void gearRatio6(char *context, char *out) {
    formatGearRatio(context, out, 6, SETTING_GEAR_RATIOS + 6);
}

void gearRatio7(char *context, char *out) {
    formatGearRatio(context, out, 7, SETTING_GEAR_RATIOS + 7);
}

void gearRatioFinal(char *context, char *out) {
    formatGearRatio(context, out, 0, SETTING_FINAL_DRIVE);
}

void gearRatioAuto(char *context, char *out) {
    if (selectedTuningCar()) {
        EntryCarSpec *parts = tunedCar(context);
        int minVal = gearSettings(parts)->minTopSpeed;
        int maxVal = gearSettings(parts)->maxTopSpeed;
        if (minVal != maxVal) {
            pdistd::sprintf(out, "%s %d", SettingTranslations[2],
                parts->settings[SETTING_TOP_SPEED]);
            return;
        }
    }
    strcpy(out, "----");
}

void aeroF(char *context, char *out) {
    if (selectedTuningCar() && checkAeroRange()) {
        formatTextBuffer(out, "%1.2t", tunedCar(context)->settings[SETTING_DOWNFORCE_FRONT], "");
    } else {
        strcpy(out, "----");
    }
}

void aeroR(char *context, char *out) {
    if (selectedTuningCar() && checkAeroRange()) {
        formatTextBuffer(out, "%1.2t", tunedCar(context)->settings[SETTING_DOWNFORCE_REAR], "");
    } else {
        strcpy(out, "----");
    }
}

void elecAycc(char *context, char *out) {
    if (selectedTuningCar() && checkOtherType35()) {
        formatTextBuffer(out, "%d", tunedCar(context)->settings[SETTING_LSD_INITIAL_REAR], "");
    } else {
        strcpy(out, "----");
    }
}

void elecAscc(char *context, char *out) {
    if (selectedTuningCar() && checkAssistA()) {
        formatTextBuffer(out, "%s %d", SettingTranslations[2],
            tunedCar(context)->settings[SETTING_STABILITY_0] - 1);
    } else {
        strcpy(out, "----");
    }
}

void elecTcsc(char *context, char *out) {
    if (selectedTuningCar() && checkAssistB()) {
        EntryCarSpec *parts = tunedCar(context);
        const char *fmt = "%s %d";
        const char *const *units = SettingTranslations;
        int maxVal = assistSettingsB(parts)->levels;
        formatTextBuffer(out, fmt, units[2], maxVal - parts->settings[SETTING_TRACTION_CONTROL]);
    } else {
        strcpy(out, "----");
    }
}

void elecVcdc(char *context, char *out) {
    if (selectedTuningCar() && checkOtherRange()) {
        formatTextBuffer(out, "%d %%", tunedCar(context)->settings[SETTING_CENTER_DIFF], "");
    } else {
        strcpy(out, "----");
    }
}

void *gearChart(char *context) {
    if (!selectedTuningCar())
        return 0;
    return ((TuningPage *)context)->carHeader;
}

void partsEngComputer(char *context, char *out) {
    if (selectedTuningCar()) {
        strcpy(out, engComputerName(context + 0xe50));
    } else {
        strcpy(out, "----");
    }
}

void partsEngMuffler(char *context, char *out) {
    if (selectedTuningCar()) {
        strcpy(out, engMufflerName(context + 0xe50));
    } else {
        strcpy(out, "----");
    }
}

void partsEngTurbine(char *context, char *out) {
    if (selectedTuningCar()) {
        strcpy(out, engTurbineName(context + 0xe50));
    } else {
        strcpy(out, "----");
    }
}

void partsEngInterCooler(char *context, char *out) {
    if (selectedTuningCar()) {
        strcpy(out, engInterCoolerName(context + 0xe50));
    } else {
        strcpy(out, "----");
    }
}

void partsEngDisplacement(char *context, char *out) {
    if (selectedTuningCar()) {
        strcpy(out, engDisplacementName(context + 0xe50));
    } else {
        strcpy(out, "----");
    }
}

void partsEngNaTune(char *context, char *out) {
    if (selectedTuningCar()) {
        strcpy(out, engNaTuneName(context + 0xe50));
    } else {
        strcpy(out, "----");
    }
}

void partsEngPortPolish(char *context, char *out) {
    if (selectedTuningCar()) {
        strcpy(out, engPortPolishName(context + 0xe50));
    } else {
        strcpy(out, "----");
    }
}

void partsEngEngineBalance(char *context, char *out) {
    if (selectedTuningCar()) {
        strcpy(out, engEngineBalanceName(context + 0xe50));
    } else {
        strcpy(out, "----");
    }
}

void partsSusSKit(char *context, char *out) {
    if (selectedTuningCar()) {
        strcpy(out, susSKitName(context + 0xe50));
    } else {
        strcpy(out, "----");
    }
}

void partsSusBKit(char *context, char *out) {
    if (selectedTuningCar()) {
        strcpy(out, susBKitName(context + 0xe50));
    } else {
        strcpy(out, "----");
    }
}

void partsSusBBalance(char *context, char *out) {
    if (selectedTuningCar()) {
        strcpy(out, susBBalanceName(context + 0xe50));
    } else {
        strcpy(out, "----");
    }
}

void partsDrvMission(char *context, char *out) {
    if (selectedTuningCar()) {
        strcpy(out, drvMissionName(context + 0xe50));
    } else {
        strcpy(out, "----");
    }
}

void partsDrvClutch(char *context, char *out) {
    if (selectedTuningCar()) {
        strcpy(out, drvClutchName(context + 0xe50));
    } else {
        strcpy(out, "----");
    }
}

void partsDrvFly(char *context, char *out) {
    if (selectedTuningCar()) {
        strcpy(out, drvFlyName(context + 0xe50));
    } else {
        strcpy(out, "----");
    }
}

void partsDrvLsd(char *context, char *out) {
    if (selectedTuningCar()) {
        strcpy(out, drvLsdName(context + 0xe50));
    } else {
        strcpy(out, "----");
    }
}

void partsDrvShaft(char *context, char *out) {
    if (selectedTuningCar()) {
        strcpy(out, drvShaftName(context + 0xe50));
    } else {
        strcpy(out, "----");
    }
}

void partsOthAsmS(char *context, char *out) {
    if (selectedTuningCar()) {
        strcpy(out, othAsmSName(context + 0xe50));
    } else {
        strcpy(out, "----");
    }
}

void partsOthTcsS(char *context, char *out) {
    if (selectedTuningCar()) {
        strcpy(out, othTcsSName(context + 0xe50));
    } else {
        strcpy(out, "----");
    }
}

void partsOthVcdS(char *context, char *out) {
    if (selectedTuningCar()) {
        strcpy(out, othVcdSName(context + 0xe50));
    } else {
        strcpy(out, "----");
    }
}

void partsOthWeightR(char *context, char *out) {
    if (selectedTuningCar()) {
        strcpy(out, othWeightRName(context + 0xe50));
    } else {
        strcpy(out, "----");
    }
}

void formatFirstSettingName(TuningSettingTarget *target, char *out) {
    TuningSelection *selection = reinterpret_cast<TuningSelection *>(
        reinterpret_cast<unsigned char *>(gt2k_game::getGameStatus()) + 0x307c8);
    if (selection->car) {
        {
            TuningSelection *raceSelection = reinterpret_cast<TuningSelection *>(
                reinterpret_cast<unsigned char *>(gt2k_game::getGameStatus()) + 0x307c8);
            const char *code = raceSelection->raceCode;
            RaceDbScope db;
            if (db.select(carDatabaseKey(code)) && db.record->raceType == 9) {
                if (reinterpret_cast<const CarInformationFlags *>(&target->spec)->test(66)) {
                    strcpy(out, alternateTuningPartLabel(66));
                } else {
                    strcpy(out, "----");
                }
                return;
            }
        }
        strcpy(out, firstSettingName(&target->spec));
    } else {
        strcpy(out, "----");
    }
}

void formatSecondSettingName(TuningSettingTarget *target, char *out) {
    TuningSelection *selection = reinterpret_cast<TuningSelection *>(
        reinterpret_cast<unsigned char *>(gt2k_game::getGameStatus()) + 0x307c8);
    if (selection->car) {
        {
            TuningSelection *raceSelection = reinterpret_cast<TuningSelection *>(
                reinterpret_cast<unsigned char *>(gt2k_game::getGameStatus()) + 0x307c8);
            const char *code = raceSelection->raceCode;
            RaceDbScope db;
            if (db.select(carDatabaseKey(code)) && db.record->raceType == 9) {
                if (reinterpret_cast<const CarInformationFlags *>(&target->spec)->test(66)) {
                    strcpy(out, alternateTuningPartLabel(66));
                } else {
                    strcpy(out, "----");
                }
                return;
            }
        }
        strcpy(out, secondSettingName(&target->spec));
    } else {
        strcpy(out, "----");
    }
}

void partsOthAycS(char *context, char *out) {
    if (selectedTuningCar()) {
        if (otherPartType(context + 0xe50) == 35)
            strcpy(out, tuningPartLabel(84));
        else
            strcpy(out, tuningPartLabel(83));
    } else {
        strcpy(out, "----");
    }
}

bool attachCpuOff(char *context) {
    if (!selectedTuningCar()) return false;
    return computerPartType(tunedCar(context)) == 8;
}

bool attachCpuOn(char *context) {
    if (!selectedTuningCar()) return false;
    return computerPartType(tunedCar(context)) == 9;
}

bool attachMufNormal(char *context) {
    if (!selectedTuningCar()) return false;
    return mufflerPartType(tunedCar(context)) == 36;
}

bool attachMufSports(char *context) {
    if (!selectedTuningCar()) return false;
    return mufflerPartType(tunedCar(context)) == 37;
}

bool attachMufSemiRacing(char *context) {
    if (!selectedTuningCar()) return false;
    return mufflerPartType(tunedCar(context)) == 38;
}

bool attachMufRacing(char *context) {
    if (!selectedTuningCar()) return false;
    return mufflerPartType(tunedCar(context)) == 39;
}

bool attachTurOff(char *context) {
    if (!selectedTuningCar()) return false;
    return turbinePartType(tunedCar(context)) == 78;
}

bool attachTurStage1(char *context) {
    if (!selectedTuningCar()) return false;
    return turbinePartType(tunedCar(context)) == 79;
}

bool attachTurStage2(char *context) {
    if (!selectedTuningCar()) return false;
    return turbinePartType(tunedCar(context)) == 80;
}

bool attachTurStage3(char *context) {
    if (!selectedTuningCar()) return false;
    return turbinePartType(tunedCar(context)) == 81;
}

bool attachTurStage4(char *context) {
    if (!selectedTuningCar()) return false;
    return turbinePartType(tunedCar(context)) == 82;
}

bool attachCooNormal(char *context) {
    if (!selectedTuningCar()) return false;
    return intercoolerPartType(tunedCar(context)) == 23;
}

bool attachCoo1(char *context) {
    if (!selectedTuningCar()) return false;
    return intercoolerPartType(tunedCar(context)) == 24;
}

bool attachCoo2(char *context) {
    if (!selectedTuningCar()) return false;
    return intercoolerPartType(tunedCar(context)) == 25;
}

bool attachNatOff(char *context) {
    if (!selectedTuningCar()) return false;
    return naTunePartType(tunedCar(context)) == 40;
}

bool attachNatStage1(char *context) {
    if (!selectedTuningCar()) return false;
    return naTunePartType(tunedCar(context)) == 41;
}

bool attachNatStage2(char *context) {
    if (!selectedTuningCar()) return false;
    return naTunePartType(tunedCar(context)) == 42;
}

bool attachNatStage3(char *context) {
    if (!selectedTuningCar()) return false;
    return naTunePartType(tunedCar(context)) == 43;
}

bool attachSusNormal(char *context) {
    if (!selectedTuningCar()) return false;
    return suspensionType(tunedCar(context)) == 50;
}

bool attachSusSports(char *context) {
    if (!selectedTuningCar()) return false;
    return suspensionType(tunedCar(context)) == 51;
}

bool attachSusSemiRacing(char *context) {
    if (!selectedTuningCar()) return false;
    return suspensionType(tunedCar(context)) == 52;
}

bool attachSusRacing(char *context) {
    if (!selectedTuningCar()) return false;
    return suspensionType(tunedCar(context)) == 53;
}

bool attachBrkNormal(char *context) {
    if (!selectedTuningCar()) return false;
    return brakePartType(tunedCar(context)) == 0;
}

bool attachBrkRacing(char *context) {
    if (!selectedTuningCar()) return false;
    return brakePartType(tunedCar(context)) == 1;
}

bool attachBrcOff(char *context) {
    if (!selectedTuningCar()) return false;
    return brakeControllerPartType(tunedCar(context)) == 2;
}

bool attachBrcOn(char *context) {
    if (!selectedTuningCar()) return false;
    return brakeControllerPartType(tunedCar(context)) == 3;
}

bool attachMsnNormal(char *context) {
    if (!selectedTuningCar()) return false;
    return transmissionPartType(tunedCar(context)) == 19;
}

bool attachMsnClose(char *context) {
    if (!selectedTuningCar()) return false;
    return transmissionPartType(tunedCar(context)) == 20;
}

bool attachMsnSuperClose(char *context) {
    if (!selectedTuningCar()) return false;
    return transmissionPartType(tunedCar(context)) == 21;
}

bool attachMsnVariable(char *context) {
    if (!selectedTuningCar()) return false;
    return transmissionPartType(tunedCar(context)) == 22;
}

bool attachCltNormal(char *context) {
    if (!selectedTuningCar()) return false;
    return clutchPartType(tunedCar(context)) == 4;
}

bool attachCltBig(char *context) {
    if (!selectedTuningCar()) return false;
    return clutchPartType(tunedCar(context)) == 5;
}

bool attachCltTwin(char *context) {
    if (!selectedTuningCar()) return false;
    return clutchPartType(tunedCar(context)) == 6;
}

bool attachCltTriple(char *context) {
    if (!selectedTuningCar()) return false;
    return clutchPartType(tunedCar(context)) == 7;
}

bool attachFlyNormal(char *context) {
    if (!selectedTuningCar()) return false;
    return flywheelPartType(tunedCar(context)) == 15;
}

bool attachFlyLight(char *context) {
    if (!selectedTuningCar()) return false;
    return flywheelPartType(tunedCar(context)) == 16;
}

bool attachFlyCrmo(char *context) {
    if (!selectedTuningCar()) return false;
    return flywheelPartType(tunedCar(context)) == 17;
}

bool attachFlyLightCrmo(char *context) {
    if (!selectedTuningCar()) return false;
    return flywheelPartType(tunedCar(context)) == 18;
}

bool attachLsdNormal(char *context) {
    if (!selectedTuningCar()) return false;
    return otherPartType(tunedCar(context)) == 30;
}

bool attachLsd2way(char *context) {
    if (!selectedTuningCar()) return false;
    return otherPartType(tunedCar(context)) == 32;
}

bool attachLsd15way(char *context) {
    if (!selectedTuningCar()) return false;
    return otherPartType(tunedCar(context)) == 33;
}

bool attachLsd1way(char *context) {
    if (!selectedTuningCar()) return false;
    return otherPartType(tunedCar(context)) == 31;
}

bool attachLsdVariable(char *context) {
    if (!selectedTuningCar()) return false;
    return otherPartType(tunedCar(context)) == 34;
}

bool attachLsdAycc(char *context) {
    if (!selectedTuningCar()) return false;
    return otherPartType(tunedCar(context)) == 35;
}

bool attachShfNormal(char *context) {
    if (!selectedTuningCar()) return false;
    return propellerShaftPartType(tunedCar(context)) == 46;
}

bool attachShfPropeller(char *context) {
    if (!selectedTuningCar()) return false;
    return propellerShaftPartType(tunedCar(context)) == 47;
}

bool attachTirFNormal(char *context) {
    if (!selectedTuningCar()) return false;
    return tunedCar(context)->firstSetting() == 56;
}

bool attachTirFSports(char *context) {
    if (!selectedTuningCar()) return false;
    return tunedCar(context)->firstSetting() == 57;
}

bool attachTirFRacingSh(char *context) {
    if (!selectedTuningCar()) return false;
    return tunedCar(context)->firstSetting() == 58;
}

bool attachTirFRacingH(char *context) {
    if (!selectedTuningCar()) return false;
    return tunedCar(context)->firstSetting() == 59;
}

bool attachTirFRacingMh(char *context) {
    if (!selectedTuningCar()) return false;
    return tunedCar(context)->firstSetting() == 60;
}

bool attachTirFRacingM(char *context) {
    if (!selectedTuningCar()) return false;
    return tunedCar(context)->firstSetting() == 61;
}

bool attachTirFRacingMs(char *context) {
    if (!selectedTuningCar()) return false;
    return tunedCar(context)->firstSetting() == 62;
}

bool attachTirFRacingS(char *context) {
    if (!selectedTuningCar()) return false;
    return tunedCar(context)->firstSetting() == 63;
}

bool attachTirFRacingSs(char *context) {
    if (!selectedTuningCar()) return false;
    return tunedCar(context)->firstSetting() == 64;
}

bool attachTirFControl(char *context) {
    if (!selectedTuningCar()) return false;
    return tunedCar(context)->firstSetting() == 65;
}

bool attachTirRNormal(char *context) {
    if (!selectedTuningCar()) return false;
    return tunedCar(context)->secondSetting() == 67;
}

bool attachTirRSports(char *context) {
    if (!selectedTuningCar()) return false;
    return tunedCar(context)->secondSetting() == 68;
}

bool attachTirRRacingSh(char *context) {
    if (!selectedTuningCar()) return false;
    return tunedCar(context)->secondSetting() == 69;
}

bool attachTirRRacingH(char *context) {
    if (!selectedTuningCar()) return false;
    return tunedCar(context)->secondSetting() == 70;
}

bool attachTirRRacingMh(char *context) {
    if (!selectedTuningCar()) return false;
    return tunedCar(context)->secondSetting() == 71;
}

bool attachTirRRacingM(char *context) {
    if (!selectedTuningCar()) return false;
    return tunedCar(context)->secondSetting() == 72;
}

bool attachTirRRacingMs(char *context) {
    if (!selectedTuningCar()) return false;
    return tunedCar(context)->secondSetting() == 73;
}

bool attachTirRRacingS(char *context) {
    if (!selectedTuningCar()) return false;
    return tunedCar(context)->secondSetting() == 74;
}

bool attachTirRRacingSs(char *context) {
    if (!selectedTuningCar()) return false;
    return tunedCar(context)->secondSetting() == 75;
}

bool attachTirRControl(char *context) {
    if (!selectedTuningCar()) return false;
    return tunedCar(context)->secondSetting() == 76;
}

bool attachAycOff(char *context) {
    if (!selectedTuningCar()) return true;
    return otherPartType(tunedCar(context)) != 35;
}

bool attachAycOn(char *context) {
    if (!selectedTuningCar()) return false;
    return otherPartType(tunedCar(context)) == 35;
}

bool attachSmsOff(char *context) {
    if (!selectedTuningCar()) return false;
    return asmPartType(tunedCar(context)) == 83;
}

bool attachSmsOn(char *context) {
    if (!selectedTuningCar()) return false;
    return asmPartType(tunedCar(context)) == 84;
}

bool attachTcsOff(char *context) {
    if (!selectedTuningCar()) return false;
    return tcsPartType(tunedCar(context)) == 54;
}

bool attachTcsOn(char *context) {
    if (!selectedTuningCar()) return false;
    return tcsPartType(tunedCar(context)) == 55;
}

bool attachVcdOff(char *context) {
    if (!selectedTuningCar()) return false;
    return vcdPartType(tunedCar(context)) == 85;
}

bool attachVcdOn(char *context) {
    if (!selectedTuningCar()) return false;
    return vcdPartType(tunedCar(context)) == 86;
}

namespace gt2k_menu {

// The "gear_setup" record places no item, so its factory returns none. It keeps the active
// page's gear sliders for updateCarSettingSelection to move with the auto level.
Item *collectGearSliders(SettingControl *control) {
    Slider **sliders = control->gearSliders;
    for (int i = 0; i < 8; i++) {
        sliders[i] = 0;
    }
    control->gearAutoLevel = 0;

    SettingPageLists *lists = reinterpret_cast<SettingPageLists *>(control);
    ListIterator<Button> buttons(lists->pages[lists->depth]);
    while (Button *button = buttons.next()) {
        do {
            if (garageNamesMatch(button->name(), "slider_gear_ratio_1")) {
                sliders[0] = dynamic_cast<Slider *>(button);
                if (sliders[0]) sliders[0]->hideThumb();
                break;
            }
            if (garageNamesMatch(button->name(), "slider_gear_ratio_2")) {
                sliders[1] = dynamic_cast<Slider *>(button);
                if (sliders[1]) sliders[1]->hideThumb();
                break;
            }
            if (garageNamesMatch(button->name(), "slider_gear_ratio_3")) {
                sliders[2] = dynamic_cast<Slider *>(button);
                if (sliders[2]) sliders[2]->hideThumb();
                break;
            }
            if (garageNamesMatch(button->name(), "slider_gear_ratio_4")) {
                sliders[3] = dynamic_cast<Slider *>(button);
                if (sliders[3]) sliders[3]->hideThumb();
                break;
            }
            if (garageNamesMatch(button->name(), "slider_gear_ratio_5")) {
                sliders[4] = dynamic_cast<Slider *>(button);
                if (sliders[4]) sliders[4]->hideThumb();
                break;
            }
            if (garageNamesMatch(button->name(), "slider_gear_ratio_6")) {
                sliders[5] = dynamic_cast<Slider *>(button);
                if (sliders[5]) sliders[5]->hideThumb();
                break;
            }
            if (garageNamesMatch(button->name(), "slider_gear_ratio_7")) {
                sliders[6] = dynamic_cast<Slider *>(button);
                if (sliders[6]) sliders[6]->hideThumb();
                break;
            }
            if (garageNamesMatch(button->name(), "slider_gear_ratio_final")) {
                sliders[7] = dynamic_cast<Slider *>(button);
                break;
            }
            if (garageNamesMatch(button->name(), "slider_gear_auto_level")) {
                control->gearAutoLevel = button;
                break;
            }
        } while (0);
    }

    // The original counts these eight steps and does nothing in them.
    for (int i = 0; i < 8; i++) {
    }
    control->gearScrollState = 0;
    control->gearAutoEnabled = 0;
    return 0;
}

} // namespace gt2k_menu

bool disableSpringRate() {
    return !checkSuspensionRange33();
}

bool disableRideHeight() {
    return !checkSuspensionLimits();
}

bool disableDamper() {
    return !checkSuspensionType();
}

bool disableBoundRebound() {
    return !checkSuspensionType53();
}

bool disableCamber() {
    return !checkSuspensionRange17();
}

bool disableToe() {
    return !checkSuspensionRange23();
}

bool disableStabilizer() {
    return !checkSuspensionMode();
}

bool disableBrakeBalance() {
    return !checkBrakeMode();
}

bool disableLsdInitial() {
    return !checkDifferentialRange19();
}

bool disableLsdAccel() {
    return !checkDifferentialRange22();
}

bool disableLsdDecrease() {
    return !checkDifferentialRange25();
}

bool disableGearRatio() {
    return !checkGearRange();
}

bool disableAero() {
    return !checkAeroRange();
}

bool disableAyc() {
    return !checkOtherType35();
}

bool disableAsm() {
    return !checkAssistA();
}

bool disableTcs() {
    return !checkAssistB();
}

bool disableVcd() {
    return !checkOtherRange();
}

namespace gt2k_menu {

SteeringItem *createStockTurbineItem(void *, void *res, void *, void *arg) {
    TuningCar *car = selectedTuningCar();
    if (car && hasStockTurbine(car->parts)) {
        return new SteeringItem("name_normal", res, arg);
    } else {
        return new SteeringItem("name_none", res, arg);
    }
}

} // namespace gt2k_menu

// Japan v1.01 looks up the active garage car directly; US and EU read the cached tuning selection pointer.
void userCarname(char *, char *out) {
#if !GT3_CONVERTED_UNITS
    TuningCar *car = reinterpret_cast<TuningCar *>(savedGarageSelectedCar(reinterpret_cast<unsigned int>(gt2k_game::getGameStatus())));
#else
    TuningCar *car = selectedTuningCar();
#endif
    if (car) {
        strcpy(out, ((const EntryCarSpec *)car->parts)->modelId());
    } else {
        out[0] = 0;
    }
}

void formatSelectedPower(char *context, char *out) {
// The Japanese release looks the selected car up; later releases keep a pointer to it.
#if !GT3_CONVERTED_UNITS
    void *car = savedGarageSelectedCar(reinterpret_cast<unsigned int>(gt2k_game::getGameStatus()));
#else
    char *garage = reinterpret_cast<char *>(gt2k_game::getGameStatus()) + 0x307c8;
    void *car = *reinterpret_cast<void **>(garage + 0x540);
#endif
    if (car) {
        int power, rpm;
        carEntryPower(reinterpret_cast<GarageCarEntry *>(context + 0xe40), &power, &rpm);
#if !GT3_CONVERTED_UNITS
        pdistd::sprintf(out, "%d ps", power);
#else
        pdistd::sprintf(out, "%d %s", power, raceUnits.powerLabel());
#endif
    } else out[0] = 0;
}

extern gt2k_menu::Item *createScriptedItem(int, const void *arg, int, const void *data);

namespace gt2k_menu {

class BoolItem;
class CallbackText;
class SettingControl;
class SteeringItem;

BoolItem *createBoolItem(void *context, unsigned int res, int, unsigned int arg, int (*predicate)(void *), int isStatic);
CallbackText *createCallbackText(void *owner, unsigned int a, int unused, unsigned int b,
                                 void (*callback)(void *, char *, int), int flag);
Item *createGearChart(void *owner, const PageResources *res, int, const ItemDef *def, GearChartCarSpec *(*getSpec)(void *));
Item *collectGearSliders(SettingControl *control);

extern WidgetRecord g_settingRecords[];

WidgetRecord g_settingRecords[161] = {
    WidgetRecord("aero_f", createCallbackText, aeroF),
    WidgetRecord("aero_r", createCallbackText, aeroR),
    WidgetRecord("attach_ayc_off", createBoolItem, attachAycOff),
    WidgetRecord("attach_ayc_on", createBoolItem, attachAycOn),
    WidgetRecord("attach_brc_off", createBoolItem, attachBrcOff),
    WidgetRecord("attach_brc_on", createBoolItem, attachBrcOn),
    WidgetRecord("attach_brk_normal", createBoolItem, attachBrkNormal),
    WidgetRecord("attach_brk_racing", createBoolItem, attachBrkRacing),
    WidgetRecord("attach_clt_big", createBoolItem, attachCltBig),
    WidgetRecord("attach_clt_normal", createBoolItem, attachCltNormal),
    WidgetRecord("attach_clt_triple", createBoolItem, attachCltTriple),
    WidgetRecord("attach_clt_twin", createBoolItem, attachCltTwin),
    WidgetRecord("attach_coo_1", createBoolItem, attachCoo1),
    WidgetRecord("attach_coo_2", createBoolItem, attachCoo2),
    WidgetRecord("attach_coo_normal", createBoolItem, attachCooNormal),
    WidgetRecord("attach_cpu_off", createBoolItem, attachCpuOff),
    WidgetRecord("attach_cpu_on", createBoolItem, attachCpuOn),
    WidgetRecord("attach_fly_crmo", createBoolItem, attachFlyCrmo),
    WidgetRecord("attach_fly_light", createBoolItem, attachFlyLight),
    WidgetRecord("attach_fly_light_crmo", createBoolItem, attachFlyLightCrmo),
    WidgetRecord("attach_fly_normal", createBoolItem, attachFlyNormal),
    WidgetRecord("attach_lsd_15way", createBoolItem, attachLsd15way),
    WidgetRecord("attach_lsd_1way", createBoolItem, attachLsd1way),
    WidgetRecord("attach_lsd_2way", createBoolItem, attachLsd2way),
    WidgetRecord("attach_lsd_aycc", createBoolItem, attachLsdAycc),
    WidgetRecord("attach_lsd_normal", createBoolItem, attachLsdNormal),
    WidgetRecord("attach_lsd_variable", createBoolItem, attachLsdVariable),
    WidgetRecord("attach_msn_close", createBoolItem, attachMsnClose),
    WidgetRecord("attach_msn_normal", createBoolItem, attachMsnNormal),
    WidgetRecord("attach_msn_super_close", createBoolItem, attachMsnSuperClose),
    WidgetRecord("attach_msn_variable", createBoolItem, attachMsnVariable),
    WidgetRecord("attach_muf_normal", createBoolItem, attachMufNormal),
    WidgetRecord("attach_muf_racing", createBoolItem, attachMufRacing),
    WidgetRecord("attach_muf_semi_racing", createBoolItem, attachMufSemiRacing),
    WidgetRecord("attach_muf_sports", createBoolItem, attachMufSports),
    WidgetRecord("attach_nat_off", createBoolItem, attachNatOff),
    WidgetRecord("attach_nat_stage1", createBoolItem, attachNatStage1),
    WidgetRecord("attach_nat_stage2", createBoolItem, attachNatStage2),
    WidgetRecord("attach_nat_stage3", createBoolItem, attachNatStage3),
    WidgetRecord("attach_shf_normal", createBoolItem, attachShfNormal),
    WidgetRecord("attach_shf_propeller", createBoolItem, attachShfPropeller),
    WidgetRecord("attach_sms_off", createBoolItem, attachSmsOff),
    WidgetRecord("attach_sms_on", createBoolItem, attachSmsOn),
    WidgetRecord("attach_sus_normal", createBoolItem, attachSusNormal),
    WidgetRecord("attach_sus_racing", createBoolItem, attachSusRacing),
    WidgetRecord("attach_sus_semi_racing", createBoolItem, attachSusSemiRacing),
    WidgetRecord("attach_sus_sports", createBoolItem, attachSusSports),
    WidgetRecord("attach_tcs_off", createBoolItem, attachTcsOff),
    WidgetRecord("attach_tcs_on", createBoolItem, attachTcsOn),
    WidgetRecord("attach_tir_f_control", createBoolItem, attachTirFControl),
    WidgetRecord("attach_tir_f_normal", createBoolItem, attachTirFNormal),
    WidgetRecord("attach_tir_f_racing_h", createBoolItem, attachTirFRacingH),
    WidgetRecord("attach_tir_f_racing_m", createBoolItem, attachTirFRacingM),
    WidgetRecord("attach_tir_f_racing_mh", createBoolItem, attachTirFRacingMh),
    WidgetRecord("attach_tir_f_racing_ms", createBoolItem, attachTirFRacingMs),
    WidgetRecord("attach_tir_f_racing_s", createBoolItem, attachTirFRacingS),
    WidgetRecord("attach_tir_f_racing_sh", createBoolItem, attachTirFRacingSh),
    WidgetRecord("attach_tir_f_racing_ss", createBoolItem, attachTirFRacingSs),
    WidgetRecord("attach_tir_f_sports", createBoolItem, attachTirFSports),
    WidgetRecord("attach_tir_r_control", createBoolItem, attachTirRControl),
    WidgetRecord("attach_tir_r_normal", createBoolItem, attachTirRNormal),
    WidgetRecord("attach_tir_r_racing_h", createBoolItem, attachTirRRacingH),
    WidgetRecord("attach_tir_r_racing_m", createBoolItem, attachTirRRacingM),
    WidgetRecord("attach_tir_r_racing_mh", createBoolItem, attachTirRRacingMh),
    WidgetRecord("attach_tir_r_racing_ms", createBoolItem, attachTirRRacingMs),
    WidgetRecord("attach_tir_r_racing_s", createBoolItem, attachTirRRacingS),
    WidgetRecord("attach_tir_r_racing_sh", createBoolItem, attachTirRRacingSh),
    WidgetRecord("attach_tir_r_racing_ss", createBoolItem, attachTirRRacingSs),
    WidgetRecord("attach_tir_r_sports", createBoolItem, attachTirRSports),
    WidgetRecord("attach_tur_off", createBoolItem, attachTurOff),
    WidgetRecord("attach_tur_stage1", createBoolItem, attachTurStage1),
    WidgetRecord("attach_tur_stage2", createBoolItem, attachTurStage2),
    WidgetRecord("attach_tur_stage3", createBoolItem, attachTurStage3),
    WidgetRecord("attach_tur_stage4", createBoolItem, attachTurStage4),
    WidgetRecord("attach_vcd_off", createBoolItem, attachVcdOff),
    WidgetRecord("attach_vcd_on", createBoolItem, attachVcdOn),
    WidgetRecord("blink", createScriptedItem),
    WidgetRecord("car_current_power", createCallbackText, formatSelectedPower),
    WidgetRecord("disable_aero", createBoolItem, disableAero),
    WidgetRecord("disable_asm", createBoolItem, disableAsm),
    WidgetRecord("disable_ayc", createBoolItem, disableAyc),
    WidgetRecord("disable_bound", createBoolItem, disableBoundRebound),
    WidgetRecord("disable_brake_balance", createBoolItem, disableBrakeBalance),
    WidgetRecord("disable_camber", createBoolItem, disableCamber),
    WidgetRecord("disable_damper", createBoolItem, disableDamper),
    WidgetRecord("disable_gear_ratio", createBoolItem, disableGearRatio),
    WidgetRecord("disable_lsd_accel", createBoolItem, disableLsdAccel),
    WidgetRecord("disable_lsd_decrease", createBoolItem, disableLsdDecrease),
    WidgetRecord("disable_lsd_initial", createBoolItem, disableLsdInitial),
    WidgetRecord("disable_rebound", createBoolItem, disableBoundRebound),
    WidgetRecord("disable_ride_height", createBoolItem, disableRideHeight),
    WidgetRecord("disable_spring_rate", createBoolItem, disableSpringRate),
    WidgetRecord("disable_stabilizer", createBoolItem, disableStabilizer),
    WidgetRecord("disable_tcs", createBoolItem, disableTcs),
    WidgetRecord("disable_toe", createBoolItem, disableToe),
    WidgetRecord("disable_vcd", createBoolItem, disableVcd),
    WidgetRecord("elec_ascc", createCallbackText, elecAscc),
    WidgetRecord("elec_aycc", createCallbackText, elecAycc),
    WidgetRecord("elec_tcsc", createCallbackText, elecTcsc),
    WidgetRecord("elec_vcdc", createCallbackText, elecVcdc),
    WidgetRecord("gear_chart", createGearChart, gearChart),
    WidgetRecord("gear_ratio_0", createCallbackText, gearRatioReverse),
    WidgetRecord("gear_ratio_1", createCallbackText, gearRatio1),
    WidgetRecord("gear_ratio_2", createCallbackText, gearRatio2),
    WidgetRecord("gear_ratio_3", createCallbackText, gearRatio3),
    WidgetRecord("gear_ratio_4", createCallbackText, gearRatio4),
    WidgetRecord("gear_ratio_5", createCallbackText, gearRatio5),
    WidgetRecord("gear_ratio_6", createCallbackText, gearRatio6),
    WidgetRecord("gear_ratio_7", createCallbackText, gearRatio7),
    WidgetRecord("gear_ratio_auto", createCallbackText, gearRatioAuto),
    WidgetRecord("gear_ratio_final", createCallbackText, gearRatioFinal),
    WidgetRecord("gear_setup", collectGearSliders),
    WidgetRecord("lsd_acl_f", createCallbackText, lsdAclF),
    WidgetRecord("lsd_acl_r", createCallbackText, lsdAclR),
    WidgetRecord("lsd_dec_f", createCallbackText, lsdDecF),
    WidgetRecord("lsd_dec_r", createCallbackText, lsdDecR),
    WidgetRecord("lsd_int_f", createCallbackText, lsdIntF),
    WidgetRecord("lsd_int_r", createCallbackText, lsdIntR),
    WidgetRecord("parts_drv_clutch", createCallbackText, partsDrvClutch),
    WidgetRecord("parts_drv_fly", createCallbackText, partsDrvFly),
    WidgetRecord("parts_drv_lsd", createCallbackText, partsDrvLsd),
    WidgetRecord("parts_drv_mission", createCallbackText, partsDrvMission),
    WidgetRecord("parts_drv_shaft", createCallbackText, partsDrvShaft),
    WidgetRecord("parts_eng_computer", createCallbackText, partsEngComputer),
    WidgetRecord("parts_eng_displacement", createCallbackText, partsEngDisplacement),
    WidgetRecord("parts_eng_engine_balance", createCallbackText, partsEngEngineBalance),
    WidgetRecord("parts_eng_inter_cooler", createCallbackText, partsEngInterCooler),
    WidgetRecord("parts_eng_muffler", createCallbackText, partsEngMuffler),
    WidgetRecord("parts_eng_na_tune", createCallbackText, partsEngNaTune),
    WidgetRecord("parts_eng_port_polish", createCallbackText, partsEngPortPolish),
    WidgetRecord("parts_eng_turbine", createCallbackText, partsEngTurbine),
    WidgetRecord("parts_oth_asm_s", createCallbackText, partsOthAsmS),
    WidgetRecord("parts_oth_ayc_s", createCallbackText, partsOthAycS),
    WidgetRecord("parts_oth_tcs_s", createCallbackText, partsOthTcsS),
    WidgetRecord("parts_oth_vcd_s", createCallbackText, partsOthVcdS),
    WidgetRecord("parts_oth_weight_r", createCallbackText, partsOthWeightR),
    WidgetRecord("parts_sus_b_balance", createCallbackText, partsSusBBalance),
    WidgetRecord("parts_sus_b_kit", createCallbackText, partsSusBKit),
    WidgetRecord("parts_sus_s_kit", createCallbackText, partsSusSKit),
    WidgetRecord("parts_tir_f", createCallbackText, formatFirstSettingName),
    WidgetRecord("parts_tir_r", createCallbackText, formatSecondSettingName),
    WidgetRecord("spring_bound_f", createCallbackText, springBoundF),
    WidgetRecord("spring_bound_r", createCallbackText, springBoundR),
    WidgetRecord("spring_brake_f", createCallbackText, springBrakeF),
    WidgetRecord("spring_brake_r", createCallbackText, springBrakeR),
    WidgetRecord("spring_camber_f", createCallbackText, springCamberF),
    WidgetRecord("spring_camber_r", createCallbackText, springCamberR),
    WidgetRecord("spring_damper_f", createCallbackText, springDamperF),
    WidgetRecord("spring_damper_r", createCallbackText, springDamperR),
    WidgetRecord("spring_height_f", createCallbackText, springHeightF),
    WidgetRecord("spring_height_r", createCallbackText, springHeightR),
    WidgetRecord("spring_rate_f", createCallbackText, springRateF),
    WidgetRecord("spring_rate_r", createCallbackText, springRateR),
    WidgetRecord("spring_rebound_f", createCallbackText, springReboundF),
    WidgetRecord("spring_rebound_r", createCallbackText, springReboundR),
    WidgetRecord("spring_stabilizer_f", createCallbackText, springStabilizerF),
    WidgetRecord("spring_stabilizer_r", createCallbackText, springStabilizerR),
    WidgetRecord("spring_toe_f", createCallbackText, springToeF),
    WidgetRecord("spring_toe_r", createCallbackText, springToeR),
    WidgetRecord("turbine_zero_name", createStockTurbineItem),
    WidgetRecord("user_carname", createCallbackText, userCarname),
};
int g_settingRecordCount = 161;

} // namespace gt2k_menu
