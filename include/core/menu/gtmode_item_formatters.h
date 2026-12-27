#ifndef GT3_CORE_MENU_GTMODE_ITEM_FORMATTERS_H
#define GT3_CORE_MENU_GTMODE_ITEM_FORMATTERS_H

namespace gt2k_menu {

// Text items call these with the page's owner, their buffer and its size.

void formatUserDay(void *, char *out, int);
void formatUserMoney(void *, char *out, int);
void formatFocusedCarName(void *, char *out, int);
void formatCarBuyPrice(void *, char *out, int);
void formatCarSellPrice(void *, char *out, int);
void formatCarColorName(void *, char *out, int);
void formatColorNameBox(void *, char *out, int);
void formatFocusedPartsName(void *, char *out, int);
void formatFocusedWheelName(void *, char *out, int);
void formatCarWeight(void *, char *out, int);

void formatOilChangePrice(void *, char *out, int);
void formatCarWashPrice(void *, char *out, int);
void formatWheelPrice(void *, char *out, int);
void formatSpecAspiration(void *, char *out, int);
void formatSpecDriveType(void *, char *out, int);
void formatSpecEngineType(void *, char *out, int);
void formatSpecMaxPower(void *, char *out, int);
void formatSpecMaxPowerReal(void *, char *out, int);
void formatSpecMaxTorque(void *, char *out, int);
void formatSpecMaxTorqueReal(void *, char *out, int);
void formatPrize1st(void *, char *out, int);
void formatPrize2nd(void *, char *out, int);
void formatPrize3rd(void *, char *out, int);
void formatPrize4th(void *, char *out, int);
void formatPrize5th(void *, char *out, int);
void formatPrize6th(void *, char *out, int);

void formatPowerWeightRatio(void *, char *out, int);
void formatPowerWeightRatioReal(void *, char *out, int);
void formatTorqueWeightRatio(void *, char *out, int);
void formatTorqueWeightRatioReal(void *, char *out, int);
void formatTreadFront(void *, char *out, int);
void formatTreadRear(void *, char *out, int);
void formatWeight(void *, char *out, int);

void formatCompletion(void *, char *out, int);
void formatAveragePrizeCar(void *, char *out, int);
void formatTotalWins(void *, char *out, int);
void formatAverageWin(void *, char *out, int);
void formatTotalRaces(void *, char *out, int);
void formatPrizeMoney(void *, char *out, int);
void formatGoldLicenses(void *, char *out, int);
void formatSilverLicenses(void *, char *out, int);
void formatBronzeLicenses(void *, char *out, int);
void formatTrophyCount(void *, char *out, int);
void formatTotalCarPrice(void *, char *out, int);

// Tuning part prices, named by the part codes of the part name table.
void formatPriceMufSports(void *, char *out, int);
void formatPriceMufSemiRacing(void *, char *out, int);
void formatPriceMufRacing(void *, char *out, int);
void formatPriceCpuOn(void *, char *out, int);
void formatPricePtpOn(void *, char *out, int);
void formatPriceEgbOn(void *, char *out, int);
void formatPriceNat1(void *, char *out, int);
void formatPriceNat2(void *, char *out, int);
void formatPriceNat3(void *, char *out, int);
void formatPriceDspOn(void *, char *out, int);
void formatPriceTbk1(void *, char *out, int);
void formatPriceTbk2(void *, char *out, int);
void formatPriceTbk3(void *, char *out, int);
void formatPriceTbk4(void *, char *out, int);
void formatPriceIclSports(void *, char *out, int);
void formatPriceIclRacingBig(void *, char *out, int);
void formatPriceSusSports(void *, char *out, int);
void formatPriceSusSemiRacing(void *, char *out, int);
void formatPriceSusRacing(void *, char *out, int);
void formatPriceBktRacing(void *, char *out, int);
void formatPriceBblOn(void *, char *out, int);
void formatPriceTmsClose(void *, char *out, int);
void formatPriceTmsSuperClose(void *, char *out, int);
void formatPriceTmsVariable(void *, char *out, int);
void formatPriceCltHigh(void *, char *out, int);
void formatPriceCltTwin(void *, char *out, int);
void formatPriceCltTriple(void *, char *out, int);
void formatPriceFlyLight(void *, char *out, int);
void formatPriceFlyCrMo(void *, char *out, int);
void formatPriceFlyLightCrMo(void *, char *out, int);
void formatPricePrpOn(void *, char *out, int);
void formatPriceLsd1(void *, char *out, int);
void formatPriceLsd15(void *, char *out, int);
void formatPriceLsd2(void *, char *out, int);
void formatPriceLsdVariable(void *, char *out, int);
void formatPriceTirControl(void *, char *out, int);
void formatPriceTirDirt(void *, char *out, int);
void formatPriceTirSports(void *, char *out, int);
void formatPriceTirSuperHard(void *, char *out, int);
void formatPriceTirHard(void *, char *out, int);
void formatPriceTirMediumHard(void *, char *out, int);
void formatPriceTirMedium(void *, char *out, int);
void formatPriceTirMediumSoft(void *, char *out, int);
void formatPriceTirSoft(void *, char *out, int);
void formatPriceTirSuperSoft(void *, char *out, int);
void formatPriceWtr1(void *, char *out, int);
void formatPriceWtr2(void *, char *out, int);
void formatPriceWtr3(void *, char *out, int);
void formatPriceAycOn(void *, char *out, int);
void formatPriceTcsOn(void *, char *out, int);
void formatPriceSmsOn(void *, char *out, int);
void formatPriceVcdOn(void *, char *out, int);

// The page manager's view of the page on screen, from its owner.
struct GtmodePageView {
    unsigned char control[0xdc8];
    int pageIndex;
    void *roots[2];
    void *pages[2];
};

void *currentPageList(GtmodePageView *view);
const unsigned *carColorList(int *count);
void selectCarColor(void *, int colorIndex);

void *createLicenseTimeGold(void *, void *resources, int, void *layout);
void *createLicenseTimeSilver(void *, void *resources, int, void *layout);
void *createLicenseTimeBronze(void *, void *resources, int, void *layout);

} // namespace gt2k_menu

#endif
