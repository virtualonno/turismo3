#ifndef GT3_CORE_MENU_TUNING_SLIDER_VALUES_H
#define GT3_CORE_MENU_TUNING_SLIDER_VALUES_H

#include "core/menu/page_resources.h"
#include "core/menu/slider_spec.h"

using gt2k_menu::SliderSpec;

// Range, current value and commit callback of each tuning slider.
SliderSpec sliderDamperF(void);
SliderSpec sliderDamperR(void);
SliderSpec sliderBoundF(void);
SliderSpec sliderBoundR(void);
SliderSpec sliderReboundF(void);
SliderSpec sliderReboundR(void);
SliderSpec sliderBrakeF(void);
SliderSpec sliderBrakeR(void);
SliderSpec sliderCamberF(void);
SliderSpec sliderCamberR(void);
SliderSpec sliderHeightF(void);
SliderSpec sliderHeightR(void);
SliderSpec sliderRateF(void);
SliderSpec sliderRateR(void);
SliderSpec sliderStabilizerF(void);
SliderSpec sliderStabilizerR(void);
SliderSpec sliderToeF(void);
SliderSpec sliderToeR(void);
SliderSpec sliderLsdInitF(void);
SliderSpec sliderLsdAcclF(void);
SliderSpec sliderLsdAcclR(void);
SliderSpec sliderLsdDeclF(void);
SliderSpec sliderLsdDeclR(void);
SliderSpec sliderAeroF(void);
SliderSpec sliderAeroR(void);
SliderSpec sliderElecAycc(void);
SliderSpec sliderElecAscc(void);
SliderSpec sliderElecVcdc(void);
SliderSpec sliderLsdInitR(char *context);
SliderSpec sliderElecTcsc(void);
SliderSpec sliderGearRatioFinal(char *context);
SliderSpec sliderGearRatio0(char *context);
SliderSpec sliderGearRatio1(char *context);
SliderSpec sliderGearRatio2(char *context);
SliderSpec sliderGearRatio3(char *context);
SliderSpec sliderGearRatio4(char *context);
SliderSpec sliderGearRatio5(char *context);
SliderSpec sliderGearRatio6(char *context);
SliderSpec sliderGearRatio7(char *context);
SliderSpec sliderCarSettingIndex(char *context);

namespace gt2k_menu {

// Page scripts name a value to give a slider its specification.
struct SliderValue : PageValue {
    template<class Build>
    SliderValue(const char *key, Build build) {
        name = key;
        value = reinterpret_cast<int>(build);
    }
};

} // namespace gt2k_menu

#endif
