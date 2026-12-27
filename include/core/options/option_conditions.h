#ifndef CORE_OPTIONS_OPTION_CONDITIONS_H
#define CORE_OPTIONS_OPTION_CONDITIONS_H

#include "core/menu/option_control.h"
#include "gt3/edition.h"

namespace gt2k_menu {

class CalibrationItem;
class HandicapItem;
class Item;
class KeyConfigItem;

// What the option page's records call: conditions on the stored settings, slider ranges, value
// texts and item factories.
int setting0Is1(const OptionControl *control);
int setting0IsNot1(const OptionControl *control);
int setting1Is1(const OptionControl *control);
int setting1IsNot1(const OptionControl *control);
int setting2Is1(const OptionControl *control);
int setting2IsNot1(const OptionControl *control);
int setting3Is1(const OptionControl *control);
int setting3IsNot1(const OptionControl *control);
int setting4Is1(const OptionControl *control);
int setting4IsNot1(const OptionControl *control);
int setting21Is1(const OptionControl *control);
int setting21IsNot1(const OptionControl *control);
int setting22Is1(const OptionControl *control);
int setting22IsNot1(const OptionControl *control);
int setting5Is1(const OptionControl *control);
int setting5IsNot1(const OptionControl *control);
int setting6Is1(const OptionControl *control);
int setting6IsNot1(const OptionControl *control);
int setting8Is1(const OptionControl *control);
int setting8IsNot1(const OptionControl *control);
int setting10Is1(const OptionControl *control);
int setting10IsNot1(const OptionControl *control);
int setting23Is1(const OptionControl *control);
int setting23IsNot1(const OptionControl *control);
int setting24Is1(const OptionControl *control);
int setting24IsNot1(const OptionControl *control);
int setting12Is1(const OptionControl *control);
int setting12IsNot1(const OptionControl *control);
int setting14Is0(const OptionControl *control);
int setting14IsNot0(const OptionControl *control);
int setting14Is1(const OptionControl *control);
int setting14IsNot1(const OptionControl *control);
int setting14Is2(const OptionControl *control);
int setting14IsNot2(const OptionControl *control);
int setting15Is0(const OptionControl *control);
int setting15IsNot0(const OptionControl *control);
int setting15Is1(const OptionControl *control);
int setting15IsNot1(const OptionControl *control);
int setting15Is2(const OptionControl *control);
int setting15IsNot2(const OptionControl *control);
int setting15Is3(const OptionControl *control);
int setting15IsNot3(const OptionControl *control);
int setting15Is4(const OptionControl *control);
int setting15IsNot4(const OptionControl *control);
int setting16Is1(const OptionControl *control);
int setting16IsNot1(const OptionControl *control);
int setting17Is0(const OptionControl *control);
int setting17IsNot0(const OptionControl *control);
int setting17Is1(const OptionControl *control);
int setting17IsNot1(const OptionControl *control);
int setting17Is2(const OptionControl *control);
int setting17IsNot2(const OptionControl *control);
int setting17Is3(const OptionControl *control);
int setting17IsNot3(const OptionControl *control);
int setting17Is4(const OptionControl *control);
int setting17IsNot4(const OptionControl *control);
int setting18Is1(const OptionControl *control);
int setting18IsNot1(const OptionControl *control);
int setting9Is1(const OptionControl *control);
int setting9IsNot1(const OptionControl *control);
void getLapsASliderRange(const OptionControl *control, int *minimum, int *maximum, int *current);
void getLapsBSliderRange(const OptionControl *control, int *minimum, int *maximum, int *current);
void getBalanceSliderRange(const OptionControl *control, int *minimum, int *maximum, int *current);
#if GT3_SCREEN_POSITION_ADJUST
void getHorizontalOffsetRange(const OptionControl *control, int *minimum, int *maximum, int *current);
void getVerticalOffsetRange(const OptionControl *control, int *minimum, int *maximum, int *current);
#endif
void formatLapsA(const OptionControl *control, char *out);
void formatLapsB(const OptionControl *control, char *out);
void formatDistanceM(const OptionControl *control, char *out);
#if GT3_SCREEN_POSITION_ADJUST
void formatHorizontalOffset(const OptionControl *control, char *out);
void formatVerticalOffset(const OptionControl *control, char *out);
#endif
KeyConfigItem *createKeyConfigA(OptionControl *control, unsigned int resources, unsigned int,
                                unsigned int rect);
KeyConfigItem *createKeyConfigB(OptionControl *control, unsigned int resources, unsigned int,
                                unsigned int rect);
KeyConfigItem *createKeyConfigC(OptionControl *control, unsigned int resources, unsigned int,
                                unsigned int rect);
KeyConfigItem *createKeyConfigD(OptionControl *control, unsigned int resources, unsigned int,
                                unsigned int rect);
KeyConfigItem *createKeyConfigE(OptionControl *control, unsigned int resources, unsigned int,
                                unsigned int rect);
KeyConfigItem *createKeyConfigF(OptionControl *control, unsigned int resources, unsigned int,
                                unsigned int rect);
Item *createSteeringTypeItem(void *, void *resources, void *, void *def, int player);
HandicapItem *createHandicapItem(OptionControl *control, void *resources, void *, void *def, void *player);
CalibrationItem *createCalibrationItem(OptionControl *control, void *resources, void *, void *def,
                                       void *axis);

} // namespace gt2k_menu

#endif
