#include "core/menu/operator_base.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#include "core/garage/reguration_result.h"
#include "core/menu/operator_list.h"
#include "core/menu/button_list_types.h"
#include "core/menu/records_menu_arg.h"
#include "core/menu/tuning_car.h"
#include "core/menu/tuning_page.h"
#include "core/menu/tuning_slider_values.h"
#include "core/menu/slider_layout.h"
#include "core/race/engine_params.h"
#include "core/menu/setting_control_type.h"

extern int applyTuningSettings(char *car);
extern int otherPartType(const void *parts);

inline int commitGearRatio(char *context, int value, int index) {
    TuningCar *car = selectedTuningCar();
    if (car) {
        if (gearSettings(car->parts)->gearCount < index)
            return 1;
        tunedCar(context)->settings[SETTING_GEAR_RATIOS + index] = value;
    }
    return 1;
}

extern void gearRatioLimits(char *settings, int index, int *min, int *max,
                            int *gearMin, int *gearMax);

template<int (*commit)(char *, int)>
inline SliderSpec makeGearSlider(char *context, int number) {
    int index = number;
    TuningCar *car = selectedTuningCar();
    if (car && gearSettings(car->parts)->gearCount >= index) {
        int min, max, gearMin, gearMax;
        gearRatioLimits(((TuningPage *)context)->carHeader, index, &min, &max, &gearMin, &gearMax);
        int current = tunedCar(context)->settings[SETTING_GEAR_RATIOS + index];
        return SliderSpec(min, max + 1, current, 1, commit, gt2k_menu::SliderCommit,
                          gearMin, gearMax + 1);
    }
    return SliderSpec(0, 1, 0, 1, commit);
}

extern "C" void buildEntryCarEngineSpec(void *equipment, void *spec);

namespace gt2k_menu {

struct GearSliderSlots {
    SliderLayout *items[8];
};

} // namespace gt2k_menu

int commitSliderDamperF(char *context, int value) {
    int result = 0;
    if (selectedTuningCar()) {
        EntryCarSpec *parts = tunedCar(context);
        parts->settings[SETTING_BOUND_FRONT_0] = value;
        parts->settings[SETTING_BOUND_FRONT_1] = value;
        parts->settings[SETTING_REBOUND_FRONT_0] = value;
        parts->settings[SETTING_REBOUND_FRONT_1] = value;
        result = applyTuningSettings(((TuningPage *)context)->carHeader);
    }
    return result;
}

SliderSpec sliderDamperF() {
    TuningCar *car = selectedTuningCar();
    if (car) {
        const EntryCarSpec *parts = (const EntryCarSpec *)car->parts;
        int maxVal = suspensionSettings(parts)->boundFront.levels + 1;
        int curVal = parts->settings[SETTING_BOUND_FRONT_0];
        return SliderSpec(1, maxVal, curVal, 1, commitSliderDamperF);
    }
    return SliderSpec(0, 1, 0, 1, commitSliderDamperF);
}

int commitSliderDamperR(char *context, int value) {
    int result = 0;
    if (selectedTuningCar()) {
        EntryCarSpec *parts = tunedCar(context);
        parts->settings[SETTING_BOUND_REAR_0] = value;
        parts->settings[SETTING_BOUND_REAR_1] = value;
        parts->settings[SETTING_REBOUND_REAR_0] = value;
        parts->settings[SETTING_REBOUND_REAR_1] = value;
        result = applyTuningSettings(((TuningPage *)context)->carHeader);
    }
    return result;
}

SliderSpec sliderDamperR() {
    TuningCar *car = selectedTuningCar();
    if (car) {
        const EntryCarSpec *parts = (const EntryCarSpec *)car->parts;
        int maxVal = suspensionSettings(parts)->boundRear.levels + 1;
        int curVal = parts->settings[SETTING_BOUND_REAR_0];
        return SliderSpec(1, maxVal, curVal, 1, commitSliderDamperR);
    }
    return SliderSpec(0, 1, 0, 1, commitSliderDamperR);
}

int commitSliderBoundF(char *context, int value) {
    int result = 0;
    if (selectedTuningCar()) {
        EntryCarSpec *parts = tunedCar(context);
        parts->settings[SETTING_BOUND_FRONT_0] = value;
        parts->settings[SETTING_BOUND_FRONT_1] = value;
        result = applyTuningSettings(((TuningPage *)context)->carHeader);
    }
    return result;
}

SliderSpec sliderBoundF() {
    TuningCar *car = selectedTuningCar();
    if (car) {
        const EntryCarSpec *parts = (const EntryCarSpec *)car->parts;
        int maxVal = suspensionSettings(parts)->boundFront.levels + 1;
        int curVal = parts->settings[SETTING_BOUND_FRONT_0];
        return SliderSpec(1, maxVal, curVal, 1, commitSliderBoundF);
    }
    return SliderSpec(0, 1, 0, 1, commitSliderBoundF);
}

int commitSliderBoundR(char *context, int value) {
    int result = 0;
    if (selectedTuningCar()) {
        EntryCarSpec *parts = tunedCar(context);
        parts->settings[SETTING_BOUND_REAR_0] = value;
        parts->settings[SETTING_BOUND_REAR_1] = value;
        result = applyTuningSettings(((TuningPage *)context)->carHeader);
    }
    return result;
}

SliderSpec sliderBoundR() {
    TuningCar *car = selectedTuningCar();
    if (car) {
        const EntryCarSpec *parts = (const EntryCarSpec *)car->parts;
        int maxVal = suspensionSettings(parts)->boundRear.levels + 1;
        int curVal = parts->settings[SETTING_BOUND_REAR_0];
        return SliderSpec(1, maxVal, curVal, 1, commitSliderBoundR);
    }
    return SliderSpec(0, 1, 0, 1, commitSliderBoundR);
}

int commitSliderReboundF(char *context, int value) {
    int result = 0;
    if (selectedTuningCar()) {
        EntryCarSpec *parts = tunedCar(context);
        parts->settings[SETTING_REBOUND_FRONT_0] = value;
        parts->settings[SETTING_REBOUND_FRONT_1] = value;
        result = applyTuningSettings(((TuningPage *)context)->carHeader);
    }
    return result;
}

SliderSpec sliderReboundF() {
    TuningCar *car = selectedTuningCar();
    if (car) {
        const EntryCarSpec *parts = (const EntryCarSpec *)car->parts;
        int maxVal = suspensionSettings(parts)->reboundFront.levels + 1;
        int curVal = parts->settings[SETTING_REBOUND_FRONT_0];
        return SliderSpec(1, maxVal, curVal, 1, commitSliderReboundF);
    }
    return SliderSpec(0, 1, 0, 1, commitSliderReboundF);
}

int commitSliderReboundR(char *context, int value) {
    int result = 0;
    if (selectedTuningCar()) {
        EntryCarSpec *parts = tunedCar(context);
        parts->settings[SETTING_REBOUND_REAR_0] = value;
        parts->settings[SETTING_REBOUND_REAR_1] = value;
        result = applyTuningSettings(((TuningPage *)context)->carHeader);
    }
    return result;
}

SliderSpec sliderReboundR() {
    TuningCar *car = selectedTuningCar();
    if (car) {
        const EntryCarSpec *parts = (const EntryCarSpec *)car->parts;
        int maxVal = suspensionSettings(parts)->reboundRear.levels + 1;
        int curVal = parts->settings[SETTING_REBOUND_REAR_0];
        return SliderSpec(1, maxVal, curVal, 1, commitSliderReboundR);
    }
    return SliderSpec(0, 1, 0, 1, commitSliderReboundR);
}

int commitSliderBrakeF(char *context, int value) {
    int result = 0;
    if (selectedTuningCar()) {
        tunedCar(context)->settings[SETTING_BRAKE_FRONT] = value;
        result = applyTuningSettings(((TuningPage *)context)->carHeader);
    }
    return result;
}

SliderSpec sliderBrakeF() {
    TuningCar *car = selectedTuningCar();
    if (car) {
        const EntryCarSpec *parts = (const EntryCarSpec *)car->parts;
        int maxVal = brakeSettings(parts)->frontLevels + 1;
        int curVal = parts->settings[SETTING_BRAKE_FRONT];
        return SliderSpec(1, maxVal, curVal, 1, commitSliderBrakeF);
    }
    return SliderSpec(0, 1, 0, 1, commitSliderBrakeF);
}

int commitSliderBrakeR(char *context, int value) {
    int result = 0;
    if (selectedTuningCar()) {
        tunedCar(context)->settings[SETTING_BRAKE_REAR] = value;
        result = applyTuningSettings(((TuningPage *)context)->carHeader);
    }
    return result;
}

SliderSpec sliderBrakeR() {
    TuningCar *car = selectedTuningCar();
    if (car) {
        const EntryCarSpec *parts = (const EntryCarSpec *)car->parts;
        int maxVal = brakeSettings(parts)->rearLevels + 1;
        int curVal = parts->settings[SETTING_BRAKE_REAR];
        return SliderSpec(1, maxVal, curVal, 1, commitSliderBrakeR);
    }
    return SliderSpec(0, 1, 0, 1, commitSliderBrakeR);
}

int commitSliderCamberF(char *context, int value) {
    int result = 0;
    if (selectedTuningCar()) {
        tunedCar(context)->settings[SETTING_CAMBER_FRONT] = value;
        result = applyTuningSettings(((TuningPage *)context)->carHeader);
    }
    return result;
}

SliderSpec sliderCamberF() {
    TuningCar *car = selectedTuningCar();
    if (car) {
        const EntryCarSpec *parts = (const EntryCarSpec *)car->parts;
        int minVal = suspensionSettings(parts)->camber[0].minimum;
        int maxVal = suspensionSettings(parts)->camber[0].maximum + 1;
        int curVal = parts->settings[SETTING_CAMBER_FRONT];
        return SliderSpec(minVal, maxVal, curVal, 1, commitSliderCamberF);
    }
    return SliderSpec(0, 1, 0, 1, commitSliderCamberF);
}

int commitSliderCamberR(char *context, int value) {
    int result = 0;
    if (selectedTuningCar()) {
        tunedCar(context)->settings[SETTING_CAMBER_REAR] = value;
        result = applyTuningSettings(((TuningPage *)context)->carHeader);
    }
    return result;
}

SliderSpec sliderCamberR() {
    TuningCar *car = selectedTuningCar();
    if (car) {
        const EntryCarSpec *parts = (const EntryCarSpec *)car->parts;
        int minVal = suspensionSettings(parts)->camber[1].minimum;
        int maxVal = suspensionSettings(parts)->camber[1].maximum + 1;
        int curVal = parts->settings[SETTING_CAMBER_REAR];
        return SliderSpec(minVal, maxVal, curVal, 1, commitSliderCamberR);
    }
    return SliderSpec(0, 1, 0, 1, commitSliderCamberR);
}

int commitSliderHeightF(char *context, int value) {
    int result = 0;
    if (selectedTuningCar()) {
        tunedCar(context)->settings[SETTING_HEIGHT_FRONT] = value;
        result = applyTuningSettings(((TuningPage *)context)->carHeader);
    }
    return result;
}

SliderSpec sliderHeightF() {
    TuningCar *car = selectedTuningCar();
    if (car) {
        const EntryCarSpec *parts = (const EntryCarSpec *)car->parts;
        int minVal = suspensionSettings(parts)->heightLimit[0].minimum;
        int maxVal = suspensionSettings(parts)->heightLimit[0].maximum + 1;
        int curVal = parts->settings[SETTING_HEIGHT_FRONT];
        return SliderSpec(minVal, maxVal, curVal, 1, commitSliderHeightF);
    }
    return SliderSpec(0, 1, 0, 1, commitSliderHeightF);
}

int commitSliderHeightR(char *context, int value) {
    int result = 0;
    if (selectedTuningCar()) {
        tunedCar(context)->settings[SETTING_HEIGHT_REAR] = value;
        result = applyTuningSettings(((TuningPage *)context)->carHeader);
    }
    return result;
}

SliderSpec sliderHeightR() {
    TuningCar *car = selectedTuningCar();
    if (car) {
        const EntryCarSpec *parts = (const EntryCarSpec *)car->parts;
        int minVal = suspensionSettings(parts)->heightLimit[1].minimum;
        int maxVal = suspensionSettings(parts)->heightLimit[1].maximum + 1;
        int curVal = parts->settings[SETTING_HEIGHT_REAR];
        return SliderSpec(minVal, maxVal, curVal, 1, commitSliderHeightR);
    }
    return SliderSpec(0, 1, 0, 1, commitSliderHeightR);
}

int commitSliderRateF(char *context, int value) {
    int result = 0;
    if (selectedTuningCar()) {
        tunedCar(context)->settings[SETTING_SPRING_RATE_FRONT] = value;
        result = applyTuningSettings(((TuningPage *)context)->carHeader);
    }
    return result;
}

SliderSpec sliderRateF() {
    TuningCar *car = selectedTuningCar();
    if (car) {
        const EntryCarSpec *parts = (const EntryCarSpec *)car->parts;
        int minVal = suspensionSettings(parts)->springRate[0].minimum;
        int maxVal = suspensionSettings(parts)->springRate[0].maximum + 1;
        int curVal = parts->settings[SETTING_SPRING_RATE_FRONT];
        return SliderSpec(minVal, maxVal, curVal, 1, commitSliderRateF);
    }
    return SliderSpec(0, 1, 0, 1, commitSliderRateF);
}

int commitSliderRateR(char *context, int value) {
    int result = 0;
    if (selectedTuningCar()) {
        tunedCar(context)->settings[SETTING_SPRING_RATE_REAR] = value;
        result = applyTuningSettings(((TuningPage *)context)->carHeader);
    }
    return result;
}

SliderSpec sliderRateR() {
    TuningCar *car = selectedTuningCar();
    if (car) {
        const EntryCarSpec *parts = (const EntryCarSpec *)car->parts;
        int minVal = suspensionSettings(parts)->springRate[1].minimum;
        int maxVal = suspensionSettings(parts)->springRate[1].maximum + 1;
        int curVal = parts->settings[SETTING_SPRING_RATE_REAR];
        return SliderSpec(minVal, maxVal, curVal, 1, commitSliderRateR);
    }
    return SliderSpec(0, 1, 0, 1, commitSliderRateR);
}

int commitSliderStabilizerF(char *context, int value) {
    int result = 0;
    if (selectedTuningCar()) {
        tunedCar(context)->settings[SETTING_STABILIZER_FRONT] = value;
        result = applyTuningSettings(((TuningPage *)context)->carHeader);
    }
    return result;
}

SliderSpec sliderStabilizerF() {
    TuningCar *car = selectedTuningCar();
    if (car) {
        const EntryCarSpec *parts = (const EntryCarSpec *)car->parts;
        int maxVal = suspensionSettings(parts)->stabilizer[0].levels + 1;
        int curVal = parts->settings[SETTING_STABILIZER_FRONT];
        return SliderSpec(1, maxVal, curVal, 1, commitSliderStabilizerF);
    }
    return SliderSpec(0, 1, 0, 1, commitSliderStabilizerF);
}

int commitSliderStabilizerR(char *context, int value) {
    int result = 0;
    if (selectedTuningCar()) {
        tunedCar(context)->settings[SETTING_STABILIZER_REAR] = value;
        result = applyTuningSettings(((TuningPage *)context)->carHeader);
    }
    return result;
}

SliderSpec sliderStabilizerR() {
    TuningCar *car = selectedTuningCar();
    if (car) {
        const EntryCarSpec *parts = (const EntryCarSpec *)car->parts;
        int maxVal = suspensionSettings(parts)->stabilizer[1].levels + 1;
        int curVal = parts->settings[SETTING_STABILIZER_REAR];
        return SliderSpec(1, maxVal, curVal, 1, commitSliderStabilizerR);
    }
    return SliderSpec(0, 1, 0, 1, commitSliderStabilizerR);
}

int commitSliderToeF(char *context, int value) {
    int result = 0;
    if (selectedTuningCar()) {
        tunedCar(context)->settings[SETTING_TOE_FRONT] = value;
        result = applyTuningSettings(((TuningPage *)context)->carHeader);
    }
    return result;
}

SliderSpec sliderToeF() {
    TuningCar *car = selectedTuningCar();
    if (car) {
        const EntryCarSpec *parts = (const EntryCarSpec *)car->parts;
        int minVal = suspensionSettings(parts)->toe[0].minimum;
        int maxVal = suspensionSettings(parts)->toe[0].maximum + 1;
        int curVal = parts->settings[SETTING_TOE_FRONT];
        return SliderSpec(minVal, maxVal, curVal, 1, commitSliderToeF);
    }
    return SliderSpec(0, 1, 0, 1, commitSliderToeF);
}

int commitSliderToeR(char *context, int value) {
    int result = 0;
    if (selectedTuningCar()) {
        tunedCar(context)->settings[SETTING_TOE_REAR] = value;
        result = applyTuningSettings(((TuningPage *)context)->carHeader);
    }
    return result;
}

SliderSpec sliderToeR() {
    TuningCar *car = selectedTuningCar();
    if (car) {
        const EntryCarSpec *parts = (const EntryCarSpec *)car->parts;
        int minVal = suspensionSettings(parts)->toe[1].minimum;
        int maxVal = suspensionSettings(parts)->toe[1].maximum + 1;
        int curVal = parts->settings[SETTING_TOE_REAR];
        return SliderSpec(minVal, maxVal, curVal, 1, commitSliderToeR);
    }
    return SliderSpec(0, 1, 0, 1, commitSliderToeR);
}

int commitSliderLsdInitF(char *context, int value) {
    int result = 0;
    if (selectedTuningCar()) {
        tunedCar(context)->settings[SETTING_LSD_INITIAL_FRONT] = value;
        result = applyTuningSettings(((TuningPage *)context)->carHeader);
    }
    return result;
}

SliderSpec sliderLsdInitF() {
    TuningCar *car = selectedTuningCar();
    if (car) {
        const EntryCarSpec *parts = (const EntryCarSpec *)car->parts;
        int minVal = differentialSettings(parts)->axles[0].initial.minimum;
        int maxVal = differentialSettings(parts)->axles[0].initial.maximum + 1;
        int curVal = parts->settings[SETTING_LSD_INITIAL_FRONT];
        return SliderSpec(minVal, maxVal, curVal, 1, commitSliderLsdInitF);
    }
    return SliderSpec(0, 1, 0, 1, commitSliderLsdInitF);
}

int commitSliderLsdAcclF(char *context, int value) {
    int result = 0;
    if (selectedTuningCar()) {
        tunedCar(context)->settings[SETTING_LSD_ACCEL_FRONT] = value;
        result = applyTuningSettings(((TuningPage *)context)->carHeader);
    }
    return result;
}

SliderSpec sliderLsdAcclF() {
    TuningCar *car = selectedTuningCar();
    if (car) {
        const EntryCarSpec *parts = (const EntryCarSpec *)car->parts;
        int minVal = differentialSettings(parts)->axles[0].accel.minimum;
        int maxVal = differentialSettings(parts)->axles[0].accel.maximum + 1;
        int curVal = parts->settings[SETTING_LSD_ACCEL_FRONT];
        return SliderSpec(minVal, maxVal, curVal, 1, commitSliderLsdAcclF);
    }
    return SliderSpec(0, 1, 0, 1, commitSliderLsdAcclF);
}

int commitSliderLsdAcclR(char *context, int value) {
    int result = 0;
    if (selectedTuningCar()) {
        tunedCar(context)->settings[SETTING_LSD_ACCEL_REAR] = value;
        result = applyTuningSettings(((TuningPage *)context)->carHeader);
    }
    return result;
}

SliderSpec sliderLsdAcclR() {
    TuningCar *car = selectedTuningCar();
    if (car) {
        const EntryCarSpec *parts = (const EntryCarSpec *)car->parts;
        int minVal = differentialSettings(parts)->axles[1].accel.minimum;
        int maxVal = differentialSettings(parts)->axles[1].accel.maximum + 1;
        int curVal = parts->settings[SETTING_LSD_ACCEL_REAR];
        return SliderSpec(minVal, maxVal, curVal, 1, commitSliderLsdAcclR);
    }
    return SliderSpec(0, 1, 0, 1, commitSliderLsdAcclR);
}

int commitSliderLsdDeclF(char *context, int value) {
    int result = 0;
    if (selectedTuningCar()) {
        tunedCar(context)->settings[SETTING_LSD_DECEL_FRONT] = value;
        result = applyTuningSettings(((TuningPage *)context)->carHeader);
    }
    return result;
}

SliderSpec sliderLsdDeclF() {
    TuningCar *car = selectedTuningCar();
    if (car) {
        const EntryCarSpec *parts = (const EntryCarSpec *)car->parts;
        int minVal = differentialSettings(parts)->axles[0].decel.minimum;
        int maxVal = differentialSettings(parts)->axles[0].decel.maximum + 1;
        int curVal = parts->settings[SETTING_LSD_DECEL_FRONT];
        return SliderSpec(minVal, maxVal, curVal, 1, commitSliderLsdDeclF);
    }
    return SliderSpec(0, 1, 0, 1, commitSliderLsdDeclF);
}

int commitSliderLsdDeclR(char *context, int value) {
    int result = 0;
    if (selectedTuningCar()) {
        tunedCar(context)->settings[SETTING_LSD_DECEL_REAR] = value;
        result = applyTuningSettings(((TuningPage *)context)->carHeader);
    }
    return result;
}

SliderSpec sliderLsdDeclR() {
    TuningCar *car = selectedTuningCar();
    if (car) {
        const EntryCarSpec *parts = (const EntryCarSpec *)car->parts;
        int minVal = differentialSettings(parts)->axles[1].decel.minimum;
        int maxVal = differentialSettings(parts)->axles[1].decel.maximum + 1;
        int curVal = parts->settings[SETTING_LSD_DECEL_REAR];
        return SliderSpec(minVal, maxVal, curVal, 1, commitSliderLsdDeclR);
    }
    return SliderSpec(0, 1, 0, 1, commitSliderLsdDeclR);
}

int commitSliderLsdInitR(char *context, int value) {
    int result = 0;
    if (selectedTuningCar()) {
        tunedCar(context)->settings[SETTING_LSD_INITIAL_REAR] = value;
        result = applyTuningSettings(((TuningPage *)context)->carHeader);
    }
    return result;
}

SliderSpec sliderLsdInitR(char *context) {
    TuningCar *car = selectedTuningCar();
    if (car && otherPartType(tunedCar(context)) != 35) {
        const EntryCarSpec *parts = (const EntryCarSpec *)car->parts;
        int minVal = differentialSettings(parts)->axles[1].initial.minimum;
        int maxVal = differentialSettings(parts)->axles[1].initial.maximum + 1;
        int curVal = parts->settings[SETTING_LSD_INITIAL_REAR];
        return SliderSpec(minVal, maxVal, curVal, 1, commitSliderLsdInitR);
    }
    return SliderSpec(0, 1, 0, 1, commitSliderLsdInitR);
}

void calculateGearRatios(char *settings, int speed, short *out)
{
    CarEngineSpec spec;
    buildEntryCarEngineSpec(settings + 16, &spec);
    spec.calculateRatios(speed * 10, out, 1);
}

void gearRatioLimits(char *settings, int index, int *min, int *max,
                     int *gearMin, int *gearMax)
{
    CarEngineSpec spec;
    short low[8], high[8];
    EntryCarSpec *parts = (EntryCarSpec *)(settings + 16);
    buildEntryCarEngineSpec(parts, &spec);
    spec.ratioLimits(parts->settings[SETTING_TOP_SPEED] * 10, (short)parts->settings[47], low,
        high);
    int count = ((const unsigned char *)gearSettings(parts))[17];
    *min = low[count];
    *max = high[1];
    *gearMin = low[index];
    *gearMax = high[index];
}

int commitSliderGearRatio0(char *context, int value) {
    return commitGearRatio(context, value, 0);
}

SliderSpec sliderGearRatio0(char *context) {
    return makeGearSlider<commitSliderGearRatio0>(context, 0);
}

int commitSliderGearRatio1(char *context, int value) {
    return commitGearRatio(context, value, 1);
}

SliderSpec sliderGearRatio1(char *context) {
    return makeGearSlider<commitSliderGearRatio1>(context, 1);
}

int commitSliderGearRatio2(char *context, int value) {
    return commitGearRatio(context, value, 2);
}

SliderSpec sliderGearRatio2(char *context) {
    return makeGearSlider<commitSliderGearRatio2>(context, 2);
}

int commitSliderGearRatio3(char *context, int value) {
    return commitGearRatio(context, value, 3);
}

SliderSpec sliderGearRatio3(char *context) {
    return makeGearSlider<commitSliderGearRatio3>(context, 3);
}

int commitSliderGearRatio4(char *context, int value) {
    return commitGearRatio(context, value, 4);
}

SliderSpec sliderGearRatio4(char *context) {
    return makeGearSlider<commitSliderGearRatio4>(context, 4);
}

int commitSliderGearRatio5(char *context, int value) {
    return commitGearRatio(context, value, 5);
}

SliderSpec sliderGearRatio5(char *context) {
    return makeGearSlider<commitSliderGearRatio5>(context, 5);
}

int commitSliderGearRatio6(char *context, int value) {
    return commitGearRatio(context, value, 6);
}

SliderSpec sliderGearRatio6(char *context) {
    return makeGearSlider<commitSliderGearRatio6>(context, 6);
}

int commitSliderGearRatio7(char *context, int value) {
    return commitGearRatio(context, value, 7);
}

SliderSpec sliderGearRatio7(char *context) {
    return makeGearSlider<commitSliderGearRatio7>(context, 7);
}

int commitSliderGearRatioFinal(char *context, int value) {
    if (selectedTuningCar()) {
        tunedCar(context)->settings[SETTING_FINAL_DRIVE] = value;
    }
    return 1;
}

SliderSpec sliderGearRatioFinal(char *context) {
    if (selectedTuningCar()) {
        EntryCarSpec *parts = tunedCar(context);
        int minVal = gearSettings(parts)->minFinalDrive;
        int maxVal = gearSettings(parts)->maxFinalDrive;
        int curVal = parts->settings[SETTING_FINAL_DRIVE];
        return SliderSpec(minVal, maxVal, curVal, 1, commitSliderGearRatioFinal);
    }
    return SliderSpec(0, 1, 0, 1, commitSliderGearRatioFinal);
}

namespace gt2k_menu {

void updateCarSettingSelection(char *page, int speed)
{
    short ratios[8];
    short low[8];
    short high[8];
    CarEngineSpec spec;
    EntryCarSpec *parts = tunedCar(page);
    calculateGearRatios(((TuningPage *)page)->carHeader, speed, ratios);
    buildEntryCarEngineSpec(parts, &spec);
    spec.ratioLimits(parts->settings[SETTING_TOP_SPEED] * 10, (short)parts->settings[47], low,
        high);
    int count = gearSettings(parts)->gearCount;
    for (int i = 0; i < 8; ++i) {
    }
    for (int i = 1; i <= count; ++i) {
        GearSliderSlots *slots = reinterpret_cast<GearSliderSlots *>(page + 0x1070);
        int idx = i - 1;
        if (slots->items[idx]) {
            slots->items[idx]->setRange(low[count], high[1] + 1, low[i], high[i] + 1);
            slots->items[idx]->setValue(ratios[i]);
        }
    }
}

int selectCarSettingIndex(char *ctrl, int index) {
    if (selectedTuningCar() == 0) {
        return 0;
    }
    EntryCarSpec *state = tunedCar(ctrl);
    state->settings[SETTING_TOP_SPEED] = index;
    updateCarSettingSelection(ctrl, index);
    state->settings[47] = state->settings[SETTING_FINAL_DRIVE];
    return 1;
}

} // namespace gt2k_menu

SliderSpec sliderCarSettingIndex(char *context) {
    if (selectedTuningCar()) {
        EntryCarSpec *parts = tunedCar(context);
        int minimum = gearSettings(parts)->minTopSpeed;
        int maximum = gearSettings(parts)->maxTopSpeed;
        int current = parts->settings[SETTING_TOP_SPEED];
        return SliderSpec(minimum, maximum + 1, current, 1, gt2k_menu::selectCarSettingIndex);
    }
    return SliderSpec(0, 1, 0, 1, gt2k_menu::selectCarSettingIndex);
}

int commitSliderAeroF(char *context, int value) {
    int result = 0;
    if (selectedTuningCar()) {
        tunedCar(context)->settings[SETTING_DOWNFORCE_FRONT] = value;
        result = applyTuningSettings(((TuningPage *)context)->carHeader);
    }
    return result;
}

SliderSpec sliderAeroF() {
    TuningCar *car = selectedTuningCar();
    if (car) {
        const EntryCarSpec *parts = (const EntryCarSpec *)car->parts;
        int minVal = aeroSettings(parts)->frontMin;
        int maxVal = aeroSettings(parts)->frontMax + 1;
        int curVal = parts->settings[SETTING_DOWNFORCE_FRONT];
        return SliderSpec(minVal, maxVal, curVal, 1, commitSliderAeroF);
    }
    return SliderSpec(0, 1, 0, 1, commitSliderAeroF);
}

int commitSliderAeroR(char *context, int value) {
    int result = 0;
    if (selectedTuningCar()) {
        tunedCar(context)->settings[SETTING_DOWNFORCE_REAR] = value;
        result = applyTuningSettings(((TuningPage *)context)->carHeader);
    }
    return result;
}

SliderSpec sliderAeroR() {
    TuningCar *car = selectedTuningCar();
    if (car) {
        const EntryCarSpec *parts = (const EntryCarSpec *)car->parts;
        int minVal = aeroSettings(parts)->rearMin;
        int maxVal = aeroSettings(parts)->rearMax + 1;
        int curVal = parts->settings[SETTING_DOWNFORCE_REAR];
        return SliderSpec(minVal, maxVal, curVal, 1, commitSliderAeroR);
    }
    return SliderSpec(0, 1, 0, 1, commitSliderAeroR);
}

int commitSliderElecAycc(char *context, int value) {
    int result = 0;
    if (selectedTuningCar()) {
        tunedCar(context)->settings[SETTING_LSD_INITIAL_REAR] = value;
        result = applyTuningSettings(((TuningPage *)context)->carHeader);
    }
    return result;
}

SliderSpec sliderElecAycc() {
    TuningCar *car = selectedTuningCar();
    if (car) {
        const EntryCarSpec *parts = (const EntryCarSpec *)car->parts;
        int minVal = differentialSettings(parts)->axles[1].initial.minimum;
        int maxVal = differentialSettings(parts)->axles[1].initial.maximum + 1;
        int curVal = parts->settings[SETTING_LSD_INITIAL_REAR];
        return SliderSpec(minVal, maxVal, curVal, 1, commitSliderElecAycc);
    }
    return SliderSpec(0, 1, 0, 1, commitSliderElecAycc);
}

int commitSliderElecAscc(char *context, int value) {
    int result = 0;
    if (selectedTuningCar()) {
        tunedCar(context)->settings[SETTING_STABILITY_0] = value;
        result = applyTuningSettings(((TuningPage *)context)->carHeader);
    }
    return result;
}

SliderSpec sliderElecAscc() {
    TuningCar *car = selectedTuningCar();
    if (car) {
        const EntryCarSpec *parts = (const EntryCarSpec *)car->parts;
        int maxVal = assistSettingsA(parts)->brakeRateLevels + 1;
        int curVal = parts->settings[SETTING_STABILITY_0];
        return SliderSpec(1, maxVal, curVal, 1, commitSliderElecAscc);
    }
    return SliderSpec(0, 1, 0, 1, commitSliderElecAscc);
}

int commitSliderElecTcsc(char *context, int value) {
    int result = 0;
    TuningCar *car = selectedTuningCar();
    if (car) {
        char *settings = ((TuningPage *)context)->carHeader;
        int maxVal = assistSettingsB(car->parts)->levels;
        int adjusted = value - 1;
        tunedCar(context)->settings[SETTING_TRACTION_CONTROL] = maxVal - adjusted;
        result = applyTuningSettings(settings);
    }
    return result;
}

SliderSpec sliderElecTcsc() {
    TuningCar *car = selectedTuningCar();
    if (car) {
        const EntryCarSpec *parts = (const EntryCarSpec *)car->parts;
        int maxBase = assistSettingsB(parts)->levels;
        int top = assistSettingsB(parts)->levels;
        int cur = parts->settings[SETTING_TRACTION_CONTROL] - 1;
        return SliderSpec(1, maxBase + 1, top - cur, 1, commitSliderElecTcsc);
    }
    return SliderSpec(0, 1, 0, 1, commitSliderElecTcsc);
}

int commitSliderElecVcdc(char *context, int value) {
    int result = 0;
    if (selectedTuningCar()) {
        tunedCar(context)->settings[SETTING_CENTER_DIFF] = value;
        result = applyTuningSettings(((TuningPage *)context)->carHeader);
    }
    return result;
}

SliderSpec sliderElecVcdc() {
    TuningCar *car = selectedTuningCar();
    if (car) {
        const EntryCarSpec *parts = (const EntryCarSpec *)car->parts;
        int minVal = otherSettings(parts)->minimum;
        int maxVal = otherSettings(parts)->maximum + 1;
        int curVal = parts->settings[SETTING_CENTER_DIFF];
        return SliderSpec(minVal, maxVal, curVal, 1, commitSliderElecVcdc);
    }
    return SliderSpec(0, 1, 0, 1, commitSliderElecVcdc);
}

namespace gt2k_menu {

extern SliderValue g_settingValues[];

SliderValue g_settingValues[40] = {
    SliderValue("slider_aero_f", sliderAeroF),
    SliderValue("slider_aero_r", sliderAeroR),
    SliderValue("slider_bound_f", sliderBoundF),
    SliderValue("slider_bound_r", sliderBoundR),
    SliderValue("slider_brake_f", sliderBrakeF),
    SliderValue("slider_brake_r", sliderBrakeR),
    SliderValue("slider_camber_f", sliderCamberF),
    SliderValue("slider_camber_r", sliderCamberR),
    SliderValue("slider_damper_f", sliderDamperF),
    SliderValue("slider_damper_r", sliderDamperR),
    SliderValue("slider_elec_ascc", sliderElecAscc),
    SliderValue("slider_elec_aycc", sliderElecAycc),
    SliderValue("slider_elec_tcsc", sliderElecTcsc),
    SliderValue("slider_elec_vcdc", sliderElecVcdc),
    SliderValue("slider_gear_auto_level", sliderCarSettingIndex),
    SliderValue("slider_gear_ratio_0", sliderGearRatio0),
    SliderValue("slider_gear_ratio_1", sliderGearRatio1),
    SliderValue("slider_gear_ratio_2", sliderGearRatio2),
    SliderValue("slider_gear_ratio_3", sliderGearRatio3),
    SliderValue("slider_gear_ratio_4", sliderGearRatio4),
    SliderValue("slider_gear_ratio_5", sliderGearRatio5),
    SliderValue("slider_gear_ratio_6", sliderGearRatio6),
    SliderValue("slider_gear_ratio_7", sliderGearRatio7),
    SliderValue("slider_gear_ratio_final", sliderGearRatioFinal),
    SliderValue("slider_height_f", sliderHeightF),
    SliderValue("slider_height_r", sliderHeightR),
    SliderValue("slider_lsd_accl_f", sliderLsdAcclF),
    SliderValue("slider_lsd_accl_r", sliderLsdAcclR),
    SliderValue("slider_lsd_decl_f", sliderLsdDeclF),
    SliderValue("slider_lsd_decl_r", sliderLsdDeclR),
    SliderValue("slider_lsd_init_f", sliderLsdInitF),
    SliderValue("slider_lsd_init_r", sliderLsdInitR),
    SliderValue("slider_rate_f", sliderRateF),
    SliderValue("slider_rate_r", sliderRateR),
    SliderValue("slider_rebound_f", sliderReboundF),
    SliderValue("slider_rebound_r", sliderReboundR),
    SliderValue("slider_stabilizer_f", sliderStabilizerF),
    SliderValue("slider_stabilizer_r", sliderStabilizerR),
    SliderValue("slider_toe_f", sliderToeF),
    SliderValue("slider_toe_r", sliderToeR),
};
int g_settingValueCount = 40;

} // namespace gt2k_menu
