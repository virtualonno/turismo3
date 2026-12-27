#ifndef GT3_CORE_MENU_TUNING_CALLBACKS_H
#define GT3_CORE_MENU_TUNING_CALLBACKS_H

// Callbacks named by the setting page records. Each receives the page as its context.

struct TuningSettingTarget;

// Write a setting of the car being tuned, or "----" where it has none.
void springRateF(char *context, char *out);
void springRateR(char *context, char *out);
void springHeightF(char *context, char *out);
void springHeightR(char *context, char *out);
void springCamberF(char *context, char *out);
void springCamberR(char *context, char *out);
void springToeF(char *context, char *out);
void springToeR(char *context, char *out);
void springStabilizerF(char *context, char *out);
void springStabilizerR(char *context, char *out);
void springBrakeF(char *context, char *out);
void springBrakeR(char *context, char *out);
void lsdIntF(char *context, char *out);
void lsdIntR(char *context, char *out);
void lsdAclF(char *context, char *out);
void lsdAclR(char *context, char *out);
void lsdDecF(char *context, char *out);
void lsdDecR(char *context, char *out);
void springDamperF(char *context, char *out);
void springDamperR(char *context, char *out);
void springBoundF(char *context, char *out);
void springBoundR(char *context, char *out);
void springReboundF(char *context, char *out);
void springReboundR(char *context, char *out);
void aeroF(char *context, char *out);
void aeroR(char *context, char *out);
void elecAycc(char *context, char *out);
void elecVcdc(char *context, char *out);
void gearRatioReverse(char *context, char *out);
void gearRatio1(char *context, char *out);
void gearRatio2(char *context, char *out);
void gearRatio3(char *context, char *out);
void gearRatio4(char *context, char *out);
void gearRatio5(char *context, char *out);
void gearRatio6(char *context, char *out);
void gearRatio7(char *context, char *out);
void gearRatioFinal(char *context, char *out);
void gearRatioAuto(char *context, char *out);
void elecAscc(char *context, char *out);
void elecTcsc(char *context, char *out);

// The car whose gearing the chart plots, or null without a selected car.
void *gearChart(char *context);

// Write the name of the part fitted in a slot.
void partsEngComputer(char *context, char *out);
void partsEngMuffler(char *context, char *out);
void partsEngTurbine(char *context, char *out);
void partsEngInterCooler(char *context, char *out);
void partsEngDisplacement(char *context, char *out);
void partsEngNaTune(char *context, char *out);
void partsEngPortPolish(char *context, char *out);
void partsEngEngineBalance(char *context, char *out);
void partsSusSKit(char *context, char *out);
void partsSusBKit(char *context, char *out);
void partsSusBBalance(char *context, char *out);
void partsDrvMission(char *context, char *out);
void partsDrvClutch(char *context, char *out);
void partsDrvFly(char *context, char *out);
void partsDrvLsd(char *context, char *out);
void partsDrvShaft(char *context, char *out);
void partsOthAsmS(char *context, char *out);
void partsOthTcsS(char *context, char *out);
void partsOthVcdS(char *context, char *out);
void partsOthWeightR(char *context, char *out);
void partsOthAycS(char *context, char *out);
void formatFirstSettingName(TuningSettingTarget *target, char *out);
void formatSecondSettingName(TuningSettingTarget *target, char *out);

void userCarname(char *context, char *out);
void formatSelectedPower(char *context, char *out);

// Whether the named part is the one fitted.
bool attachCpuOff(char *context);
bool attachCpuOn(char *context);
bool attachMufNormal(char *context);
bool attachMufSports(char *context);
bool attachMufSemiRacing(char *context);
bool attachMufRacing(char *context);
bool attachTurOff(char *context);
bool attachTurStage1(char *context);
bool attachTurStage2(char *context);
bool attachTurStage3(char *context);
bool attachTurStage4(char *context);
bool attachCooNormal(char *context);
bool attachCoo1(char *context);
bool attachCoo2(char *context);
bool attachNatOff(char *context);
bool attachNatStage1(char *context);
bool attachNatStage2(char *context);
bool attachNatStage3(char *context);
bool attachSusNormal(char *context);
bool attachSusSports(char *context);
bool attachSusSemiRacing(char *context);
bool attachSusRacing(char *context);
bool attachBrkNormal(char *context);
bool attachBrkRacing(char *context);
bool attachBrcOff(char *context);
bool attachBrcOn(char *context);
bool attachMsnNormal(char *context);
bool attachMsnClose(char *context);
bool attachMsnSuperClose(char *context);
bool attachMsnVariable(char *context);
bool attachCltNormal(char *context);
bool attachCltBig(char *context);
bool attachCltTwin(char *context);
bool attachCltTriple(char *context);
bool attachFlyNormal(char *context);
bool attachFlyLight(char *context);
bool attachFlyCrmo(char *context);
bool attachFlyLightCrmo(char *context);
bool attachLsdNormal(char *context);
bool attachLsd2way(char *context);
bool attachLsd15way(char *context);
bool attachLsd1way(char *context);
bool attachLsdVariable(char *context);
bool attachLsdAycc(char *context);
bool attachShfNormal(char *context);
bool attachShfPropeller(char *context);
bool attachTirFNormal(char *context);
bool attachTirFSports(char *context);
bool attachTirFRacingSh(char *context);
bool attachTirFRacingH(char *context);
bool attachTirFRacingMh(char *context);
bool attachTirFRacingM(char *context);
bool attachTirFRacingMs(char *context);
bool attachTirFRacingS(char *context);
bool attachTirFRacingSs(char *context);
bool attachTirFControl(char *context);
bool attachTirRNormal(char *context);
bool attachTirRSports(char *context);
bool attachTirRRacingSh(char *context);
bool attachTirRRacingH(char *context);
bool attachTirRRacingMh(char *context);
bool attachTirRRacingM(char *context);
bool attachTirRRacingMs(char *context);
bool attachTirRRacingS(char *context);
bool attachTirRRacingSs(char *context);
bool attachTirRControl(char *context);
bool attachAycOff(char *context);
bool attachAycOn(char *context);
bool attachSmsOff(char *context);
bool attachSmsOn(char *context);
bool attachTcsOff(char *context);
bool attachTcsOn(char *context);
bool attachVcdOff(char *context);
bool attachVcdOn(char *context);

// Whether the fitted parts put a setting out of reach.
bool disableSpringRate(void);
bool disableRideHeight(void);
bool disableDamper(void);
bool disableBoundRebound(void);
bool disableCamber(void);
bool disableToe(void);
bool disableStabilizer(void);
bool disableBrakeBalance(void);
bool disableLsdInitial(void);
bool disableLsdAccel(void);
bool disableLsdDecrease(void);
bool disableGearRatio(void);
bool disableAero(void);
bool disableAyc(void);
bool disableAsm(void);
bool disableTcs(void);
bool disableVcd(void);

#endif
