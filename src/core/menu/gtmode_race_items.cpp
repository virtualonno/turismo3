#define GT3_EMIT_GARAGE_CAR_VTABLES
#define GT3_EMIT_SMART_INDEX_VTABLE
#include "core/menu/operator_base.h"
#include "core/garage/garage_car.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"

static inline void instantiateGarageCarCellDtor(gt2k_menu::Cell<GarageCar> *cell) {
    cell->~Cell();
}

#include "core/garage/reguration_result_value.h"
#include "core/menu/operator_list.h"
#include "core/camera/menu_car_camera.h"
#include "core/garage/car_information_flags.h"
#include "core/garage/course_catalog.h"
#include "core/garage/database_io.h"
#include "core/garage/equipment_records.h"
#include "core/garage/equipment_string_tables.h"
#include "core/garage/garage_car_cell.h"
#include "core/garage/garage_entries.h"
#include "core/garage/license_records.h"
#include "core/garage/record_data.h"
#include "core/garage/tuning_garage.h"
#include "core/menu/button.h"
#include "core/menu/car_model_object.h"
#include "core/menu/car_model_view.h"
#include "core/menu/car_preview_color_manager.h"
#include "core/menu/event_hider.h"
#include "core/menu/event_status_object.h"
#include "core/menu/garage_car_info_format.h"
#include "core/menu/gtmode_control.h"
#include "core/menu/gtmode_item_formatters.h"
#include "core/menu/gtmode_lists.h"
#include "core/menu/image_gz.h"
#include "core/menu/menu_command.h"
#include "core/menu/menu_race_db.h"
#include "core/menu/mpeg_image.h"
#include "core/menu/object.h"
#include "core/menu/object_layouts.h"
#include "core/menu/oil_change_cylinder.h"
#include "core/menu/page_resources.h"
#include "core/menu/plist.h"
#include "core/menu/records_menu_arg.h"
#include "core/menu/result_text.h"
#include "core/menu/steering_item.h"
#include "core/menu/widget_record.h"
#include "core/race/engine_condition.h"
#include "core/race/race_database.h"
#include "core/race/race_entry.h"
#include "core/race/race_units.h"
#include "core/race/show_room_car.h"
#include "core/system/audio_rpc.h"
#include "core/system/pdistd_print_format.h"
#include "event_button_mark.h"
#include "gt3/edition.h"
#include "core/menu/smart_index_double_range.h"
#include <string.h>

// The garage unit that owns the constructor binds it under its session cell name.
__asm__("__9GarageCar = __14SessionCarCell");

RegurationResult checkRegulations(unsigned long key, void *parts);

struct EquipmentRecords;
struct EntryParts;
struct PresetCatalog;

extern "C" {
extern RaceUnits raceUnits;
void resetReplayOwner(void *navigation, int owner);
int loadCatalogPreset(PresetCatalog *catalog, int index, EntryCarSpec *car);
}

extern int licenseRecordMedal(unsigned int records, unsigned int group, unsigned int test);

extern GarageCarRecord *savedGarageSelectedCar(unsigned int status);
extern int savedGarageCarCount(unsigned int garage);
extern int savedGarageHasSuperLicense(unsigned int status);
extern void setActiveStatusSlot(unsigned int slots, unsigned int slot);
extern void carEntryPower(GarageCarEntry *entry, int *power, int *rpm);
extern void installCarPart(void *equipment, int part);
extern int lookupPartIdByName(const char *name);
extern const char *getEntryAspirationName(const void *spec);
extern const char *getEntryDriveTypeName(const void *spec);
extern const char *entryEngineTypeFirst(const void *spec);
extern const char *entryEngineTypeSecond(const void *spec);
extern const char *queryEquipmentValueB(const EntryCarSpec *spec);
extern const char *raceCategoryName(RaceDatabaseView *db, unsigned long key);
extern int equipmentVcdValue20(const EquipmentRecords *car);
extern int hasTurbine(EntryParts *car);
extern int failsStockRegulation(const EntryCarSpec *car);
extern int raceCarCount(const RaceDatabaseView *db);
extern unsigned long racePrizeCarId(const RaceDatabaseView *db, int index);
extern int getRacePrizeMoney(RaceDatabaseView *db, int place);
extern int lookupServicePrice(CourseDatabase *db, const char *name);
extern int equipmentCarFlags(const void *parts);
extern int getCarPrice(void *spec);
extern const char *alternateTuningPartLabel(int partId);
extern const char *garageCarCellName(unsigned int car);
extern void *findPageItemResourceTexture(unsigned int resources, unsigned int rect);
extern int formatTextBuffer(char *dst, const char *format, ...);
extern float getGarageCompletionRatio(TuningGarage *garage);
extern int getGarageAverageWinRate(TuningGarage *garage);
extern int countLicenseMedals(void *records, int medal);
extern long getGarageTotalCarPrice(TuningGarage *garage);
extern const char *g_partPurchasedLabel;

gt2k_menu::Item *createScriptedItem(int, const void *arg, int, const void *data);
void *createLicenseTimeLabel(void *resources, void *layout, int tier);
void *spawnGarageCarModel(void *car, int resources, int index, int layout, int mode);
int isCourseUnlocked(const char *name);

static inline GarageCarRecord *focusedCar() {
    return getSession()->currentCar;
}

static inline EntryCarSpec *focusedCarSpec() {
    return reinterpret_cast<EntryCarSpec *>(getSession()->currentCar->info);
}

static inline ShowRoomCar *showRoomCar() {
    return reinterpret_cast<ShowRoomCar *>(getCarPreviewManager()->showRoom);
}

static inline void formatRacePrize(char *out, int rank) {
    const char *raceName = getSession()->raceName;
    ScopedRaceDb db;
    db.select(carDatabaseKey(raceName));
    int prize = getRacePrizeMoney(reinterpret_cast<RaceDatabaseView *>(&db), rank);
    formatCreditsString(out, prize);
}

static unsigned char g_colorBoxCache[128];

struct CatalogCarInfo {
    char data[536];
    CatalogCarInfo() __asm__("__17GarageCarInfoInit");
    ~CatalogCarInfo();
};
__asm__("_$_14CatalogCarInfo = _$_14CarInformation");

extern int equipmentHiddenByRegion(const void *);

struct LicenseCar : EntryCarSpec {
    LicenseCar() __asm__("constructCarEquipments");
    ~LicenseCar();
    int needsAlternatePreset() { return equipmentHiddenByRegion(this); }
};
__asm__("_$_10LicenseCar = destroyCarEquipments");

struct GaragePreviewLayout {
    char state[68];
    float x, y, depth, width, height;
};

namespace gt2k_menu {

struct DriveLabels { const char *names[6]; };
struct TireLabels { const char *names[10]; };

enum { DISABLED_ITEM_COLOR = 0x804040ff };

struct ItemState;
struct ItemDef;
void initItemTransform(ItemState *item, const ItemDef *def);

struct DayLabelStyle {
    unsigned int flags;
    unsigned int color;
};

struct DayLabelLayout {
    unsigned char reserved[0x68];
    const DayLabelStyle *style;
};

struct StatusItemFormat {
    unsigned char header[8];
    const char *format;
};

struct StatusItemDef {
    unsigned char layoutState[0x68];
    const StatusItemFormat *fmt;
};

struct PartPreview {
    char control[3528];
    int current;
    void *panels[2];
    ButtonList *lists[1];
};

struct SelectedGarageCar;

struct GarageSelection {
    char settings[0x538];
    SelectedGarageCar *car;
};

struct EventMarkPage {
    char page[0xdc8];
    int current;
    void *panels[2];
    unsigned char *lists[2];
};

struct ArrowOwner {
    unsigned char controlAndPages[0xdc8];
    int index;
    Object *roots[2];
    ArrowList *lists[4];
};

struct OilChangePanel {
    GtmodeControl base;
};

class BoolItem;
class CallbackText;
struct ColorBoxHost;
class ScrollBar;
struct ScrollBarListView;

BoolItem *createBoolItem(void *context, unsigned int res, int, unsigned int arg, int (*predicate)(void *), int isStatic);
CallbackText *createCallbackText(void *owner, unsigned int a, int unused, unsigned int b,
                                 void (*callback)(void *, char *, int), int flag);
Item *createColorBox(ColorBoxHost *owner, PageResources *res, int, const void *def, const unsigned int *(*getColors)(int *outCount), void (*onChange)(void *, int));
ScrollBar *createScrollBar(void *owner, const PageResources *res, int, const ItemDef *def, ScrollBarListView *(*getList)(void *));
ResourceChild *findChild(const char *name, const ResourceGroup *group);

static inline unsigned int gameStatus() {
    return reinterpret_cast<unsigned int>(gt2k_game::getGameStatus());
}

static inline const char *selectedRaceName() {
    return reinterpret_cast<const char *>(gameStatus() + 0x3080c);
}

static inline unsigned char *currentCar() {
    return reinterpret_cast<unsigned char *>(savedGarageSelectedCar(gameStatus()));
}

static inline const RaceEntryRules *raceRules(ScopedRaceDb &view) {
    return reinterpret_cast<const RaceEntryRules *>(reinterpret_cast<RaceDatabaseView &>(view).race);
}

static inline LicenseRecords *licenseRecords() {
    return &gt2k_game::getGameStatus()->licenseRecords;
}

static inline GarageSelection *selection() {
    return reinterpret_cast<GarageSelection *>(reinterpret_cast<char *>(gt2k_game::getGameStatus()) + 0x307c8);
}

MpegImage *createMpegImage(int, const void *arg, int, const void *data) {
    return new MpegImage(data, arg);
}

} // namespace gt2k_menu

void GarageCarInfoFormatter::formatCurrentCarModel(char *out) {
    GarageCarRecord *car = savedGarageSelectedCar(reinterpret_cast<unsigned int>(gt2k_game::getGameStatus()));
    if (car != 0) {
        const EntryCarSpec *spec = reinterpret_cast<const EntryCarSpec *>(car->info);
        strcpy(out, spec->modelId());
    } else {
        out[0] = '\0';
    }
}

void GarageCarInfoFormatter::formatCurrentCarModelAndLabel(char *out) {
    GarageCarRecord *car = savedGarageSelectedCar(reinterpret_cast<unsigned int>(gt2k_game::getGameStatus()));
    if (car != 0) {
        const EntryCarSpec *spec = reinterpret_cast<const EntryCarSpec *>(car->info);
        const char *fmt = "%s%s";
        const char *model = spec->modelId();
        const char *label = spec->specLabel();
        pdistd::sprintf(out, fmt, model, label);
    } else {
        out[0] = '\0';
    }
}

namespace gt2k_menu {

void formatUserDay(void *, char *out, int) {
    pdistd::sprintf(out, "%d", getGarage()->days);
}

#if !GT3_LOCALIZED_TEXT
Item *createDayLabel(void *, const void *resources, int, const ItemDef *layout) {
    if (getGarage()->days == 1) {
        Item *label = new Item("day", resources);
        initItemTransform(reinterpret_cast<ItemState *>(label), layout);
        const DayLabelStyle *style = reinterpret_cast<const DayLabelLayout *>(layout)->style;
        if (style) label->m_color = style->color;
        return label;
    }
    return new Item(layout, resources);
}
#else
Item *createFormattedStatusItem(int, const void *arg, int, const StatusItemDef *def) {
    if (def->fmt && def->fmt->format) {
        Item *item = new Item(def, arg);
        char buf[64];
        pdistd::sprintf(buf, def->fmt->format, reinterpret_cast<unsigned int *>(gt2k_game::getGameStatus())[2]);
        item->setText(buf);
        return item;
    }
    return 0;
}
#endif

void formatUserMoney(void *, char *out, int) {
    formatCreditsString(out, getGarage()->money);
}

void formatFocusedCarName(void *, char *out, int) {
    strcpy(out, focusedCarSpec()->modelId());
}

void formatCarBuyPrice(void *, char *out, int) {
    EntryCarSpec *spec = focusedCarSpec();
    if (equipmentCarFlags(spec) & 1) {
        strcpy(out, "----");
    } else {
        formatCreditsString(out, getCarPrice(spec));
    }
}

void formatCarSellPrice(void *, char *out, int) {
    EntryCarSpec *spec = focusedCarSpec();
    if ((equipmentCarFlags(spec) >> 1) & 1) {
        strcpy(out, "----");
    } else {
        formatCreditsString(out, (long long)(getCarPrice(spec) / 4));
    }
}

} // namespace gt2k_menu

void GarageCarInfoFormatter::formatFocusedCarMileage(char *out) {
    EngineCondition *engine = &focusedCar()->engine;
    const char *fmt = "%.1t%s";
    unsigned int dist = engine->displayDistance();
    formatTextBuffer(out, fmt, dist, raceUnits.distanceLabel());
}

void GarageCarInfoFormatter::formatCurrentCarPower(char *out) {
    GarageCarRecord *car = savedGarageSelectedCar(reinterpret_cast<unsigned int>(gt2k_game::getGameStatus()));
    if (car != 0) {
        int power;
        int rpm;
        carEntryPower(reinterpret_cast<GarageCarEntry *>(car), &power, &rpm);
        FORMAT_POWER(out, power);
    } else {
        out[0] = '\0';
    }
}

void GarageCarInfoFormatter::formatPreviousCarPower(char *out) {
    int power = m_power;
    FORMAT_POWER(out, power);
}

namespace gt2k_menu {

void formatInstalledPower(PartPreview *page, char *out) {
    GarageCarEntry *car = reinterpret_cast<GarageCarEntry *>(
        savedGarageSelectedCar(reinterpret_cast<unsigned int>(gt2k_game::getGameStatus())));
    if (!car) {
        *out = 0;
        return;
    }
    GarageCar preview;
    copyCarEntry(reinterpret_cast<GarageCarEntry *>(&preview), car);
    ButtonList *list = page->lists[page->current];
    if (!list) {
        *out = 0;
        return;
    }
    const char *name = list->selectedPage();
    if (!name) {
        *out = 0;
        return;
    }
    int id = lookupPartIdByName(name);
    bool hasPart = reinterpret_cast<const CarParts *>(static_cast<CarInformation *>(&preview))->hasPart(id);
    if (!hasPart) {
        strcpy(out, "----");
        return;
    }
    installCarPart(static_cast<CarInformation *>(&preview), id);
    int power, rpm;
    carEntryPower(reinterpret_cast<GarageCarEntry *>(&preview), &power, &rpm);
#if !GT3_CONVERTED_UNITS
    pdistd::sprintf(out, "%d", power);
#else
    const char *unit = raceUnits.powerLabel();
    pdistd::sprintf(out, "%d %s", power, unit);
#endif
}

} // namespace gt2k_menu

void GarageCarInfoFormatter::formatFocusedCarDriveType(char *out) {
    const void *spec = focusedCar()->info;
    strcpy(out, getEntryDriveTypeName(spec));
}

void GarageCarInfoFormatter::formatShowRoomPeakPower(char *out) {
    int rpm;
    int power = showRoomCar()->peakPower(&rpm, ShowRoomPs, 0);
    FORMAT_SHOWROOM_POWER(out, power, rpm);
}

void GarageCarInfoFormatter::formatShowRoomPeakTorque(char *out) {
    int rpm;
    int torque = showRoomCar()->peakTorque(&rpm, ShowRoomDkgm, 0);
    FORMAT_SHOWROOM_TORQUE(out, torque, rpm);
}

namespace gt2k_menu {

// The weight label is fixed for every car.
void formatCarWeight(void *, char *out, int) {
    strcpy(out, "550t");
}

} // namespace gt2k_menu

gt2k_menu::Item *createCatalogPriceLabel(void *, void *resources, int, void *layout) {
    int price, hidden;
    {
        char name[64];
        readMenuArgString(name, (const char *)layout);
        CatalogCarInfo car;
        if (!reinterpret_cast<CarInformationFlags *>(&car)->load(carDatabaseKey(name)))
            return 0;
        price = getCarPrice(&car);
        hidden = equipmentCarFlags(&car) & 1;
    }
    gt2k_menu::Item *item = new gt2k_menu::Item(layout, resources);
    if (hidden) item->setText("----");
    else {
        char value[64], text[64];
        formatCreditsString(value, price);
        pdistd::sprintf(text, "Cr. %s", value);
        item->setText(text);
    }
    return item;
}

namespace gt2k_menu {

void formatCompletion(void *, char *out, int) {
    float ratio = getGarageCompletionRatio(getGarage());
    if (ratio == 1.0f) {
        strcpy(out, "100.0 %");
    } else {
        // A garage that is not complete never rounds up to 100 percent.
        int tenths = (int)(ratio * 1000.0f);
        if (tenths >= 1000) {
            tenths = 999;
        }
        formatTextBuffer(out, "%.1t %%", tenths);
    }
}

void formatAveragePrizeCar(void *, char *out, int) {
    TuningGarage *garage = getGarage();
    pdistd::sprintf(out, "%d", garage->prizeCars);
}

void formatTotalWins(void *, char *out, int) {
    pdistd::sprintf(out, "%d", getGarage()->wins);
}

void formatAverageWin(void *, char *out, int) {
    pdistd::sprintf(out, "%d %%", getGarageAverageWinRate(getGarage()));
}

void formatTotalRaces(void *, char *out, int) {
    pdistd::sprintf(out, "%d", getGarage()->starts);
}

} // namespace gt2k_menu

void GarageCarInfoFormatter::formatCarCount(char *out) {
    pdistd::sprintf(out, "%d", savedGarageCarCount(reinterpret_cast<unsigned int>(gt2k_game::getGameStatus())));
}

namespace gt2k_menu {

void formatPrizeMoney(void *, char *out, int) {
    formatCreditsString(out, getGarage()->prizeMoney);
}

void formatGoldLicenses(void *, char *out, int) {
    pdistd::sprintf(out, "%d", countLicenseMedals(&getGarage()->licenses, 0));
}

void formatSilverLicenses(void *, char *out, int) {
    pdistd::sprintf(out, "%d", countLicenseMedals(&getGarage()->licenses, 1));
}

void formatBronzeLicenses(void *, char *out, int) {
    pdistd::sprintf(out, "%d", countLicenseMedals(&getGarage()->licenses, 2));
}

void formatTrophyCount(void *, char *out, int) {
    pdistd::sprintf(out, "%d", getGarage()->trophies);
}

void formatTotalCarPrice(void *, char *out, int) {
    formatCreditsString(out, getGarageTotalCarPrice(getGarage()));
}

} // namespace gt2k_menu

void GarageCarInfoFormatter::formatTotalDistance(char *out) {
    const char *fmt = "%.1t %s";
    unsigned int dist = getGarage()->mileage;
    dist /= 50U;
    formatTextBuffer(out, fmt, dist, raceUnits.distanceLabel());
}

namespace gt2k_menu {

Item *createLicenseMark(void *, PageResources *resources, int, const ItemDef *rect) {
    const char *name = 0;
    switch (licenseRecords()->highestComplete()) {
    case 0: name = "lc_mark2"; break;
    case 1: name = "lc_mark1"; break;
    case 2: name = "lc_mark4"; break;
    case 3: name = "lc_mark3"; break;
    case 4: name = "lc_mark5"; break;
    }
    ResourceChild *child;
    if (name == 0 || (child = resources->hiddenChild(name)) == 0) {
        return 0;
    }
    int texture = reinterpret_cast<int>(findPageItemResourceTexture(
        reinterpret_cast<unsigned int>(resources), reinterpret_cast<unsigned int>(child)));
    Item *item = new Item(reinterpret_cast<int>(child), texture);
    initItemTransform(reinterpret_cast<ItemState *>(item), rect);
    return item;
}

Item *createSuperLicenseMark(void *, PageResources *resources, int, const ItemDef *rect) {
    const char *name = 0;
    if (licenseRecords()->complete(5, 0)) {
        name = "lc_mark6";
    }
    ResourceChild *child;
    if (name == 0 || (child = resources->hiddenChild(name)) == 0) {
        return 0;
    }
    int texture = reinterpret_cast<int>(findPageItemResourceTexture(
        reinterpret_cast<unsigned int>(resources), reinterpret_cast<unsigned int>(child)));
    Item *item = new Item(reinterpret_cast<int>(child), texture);
    initItemTransform(reinterpret_cast<ItemState *>(item), rect);
    return item;
}

Item *createLicenseName(void *, PageResources *resources) {
    const char *name = 0;
    switch (licenseRecords()->highestComplete()) {
    case -1: name = "license_no"; break;
    case 0: name = "license_b"; break;
    case 1: name = "license_a"; break;
    case 2: name = "license_ib"; break;
    case 3: name = "license_ia"; break;
    case 4: name = "license_s"; break;
    case 5: name = "license_d"; break;
    case 6: break;
    }
    ResourceChild *child;
    if (name == 0 || (child = resources->hiddenChild(name)) == 0) {
        return 0;
    }
    int texture = reinterpret_cast<int>(findPageItemResourceTexture(
        reinterpret_cast<unsigned int>(resources), reinterpret_cast<unsigned int>(child)));
    Item *item = new Item(reinterpret_cast<int>(child), texture);
    return item;
}

extern const LicenseLabels licenseMarks = {{"license_unlimited", "lc_mark_b", "lc_mark_a", "lc_mark_ib", "lc_mark_ia", "lc_mark_s", "lc_mark_r"}};

Item *createEventLicenseMark(GtModeLists *control, void *resources, int, void *rect) {
    char race[64];
    strcpy(race, control->lists[control->current]->selectedPage());
    char &last = race[strlen(race) - 1];
    if (last == '0') ++last;
    MenuRaceDb view;
    view.select(carDatabaseKey(race));
    int license = reinterpret_cast<const RaceEntryRules *>(view.race())->license;
    if (!license) return 0;
    LicenseLabels labels;
    labels = licenseMarks;
    const char *name = labels.names[license];
    return new SteeringItem(name, resources, rect);
}

Item *createLicenseCup(void *, void *resources, int, void *rect, int test) {
    int group = test >> 4;
    int number = test & 15;
    const char *name = 0;
    switch (licenseRecordMedal(
        reinterpret_cast<unsigned int>(licenseRecords()), group, number)) {
    case 0: name = "cup_gold"; break;
    case 1: name = "cup_silver"; break;
    case 2: name = "cup_bronze"; break;
    }
    return name ? new SteeringItem(name, resources, rect) : 0;
}

} // namespace gt2k_menu

void *createLicenseTimeLabel(void *resources, void *layout, int tier) {
    char text[64];
    readMenuArgString(text, (const char *)layout);
    int time = 0;
    {
        MenuRaceDb db;
        db.select(carDatabaseKey(text));
        switch (tier) {
        case 0:
            time = db.race()->targets[0].minutes * 60000 + db.race()->targets[0].seconds * 1000 +
                   db.race()->targets[0].milliseconds;
            break;
        case 1:
            time = db.race()->targets[1].minutes * 60000 + db.race()->targets[1].seconds * 1000 +
                   db.race()->targets[1].milliseconds;
            break;
        case 2:
            time = db.race()->targets[2].minutes * 60000 + db.race()->targets[2].seconds * 1000 +
                   db.race()->targets[2].milliseconds;
            break;
        }
    }
    formatResultTime(text, time);
    gt2k_menu::Item *item = new gt2k_menu::Item(layout, resources);
    item->setText(text);
    return item;
}

namespace gt2k_menu {

void *createLicenseTimeGold(void *, void *resources, int, void *layout) {
    return createLicenseTimeLabel(resources, layout, 0);
}

void *createLicenseTimeSilver(void *, void *resources, int, void *layout) {
    return createLicenseTimeLabel(resources, layout, 1);
}

void *createLicenseTimeBronze(void *, void *resources, int, void *layout) {
    return createLicenseTimeLabel(resources, layout, 2);
}

} // namespace gt2k_menu

gt2k_menu::Item *createLicenseCarLabel(void *, void *resources, int, void *layout) {
    char text[128];
    {
        char race[64];
        readMenuArgString(race, (const char *)layout);
        MenuRaceDb db;
        db.select(carDatabaseKey(race));
        LicenseCar car;
        PresetCatalog *catalog = reinterpret_cast<PresetCatalog *>(&db);
        if (GT3_LOAD_LICENSE_PRESET(catalog, &car)) {
            pdistd::sprintf(text, "%s %s", car.modelId(), car.specLabel());
        } else {
            strcpy(text, "error");
        }
    }
    gt2k_menu::Item *item = new gt2k_menu::Item(layout, resources);
    item->setText(text);
    return item;
}

gt2k_menu::Item *createLicenseSpeedLabel(void *, void *resources, int, void *layout) {
    char text[128];
    {
        char race[64];
        readMenuArgString(race, (const char *)layout);
        MenuRaceDb db;
        db.select(carDatabaseKey(race));
        LicenseCar car;
        pdistd::sprintf(text, "%d%s", db.race()->conditions[0], raceUnits.speedLabel());
    }
    gt2k_menu::Item *item = new gt2k_menu::Item(layout, resources);
    item->setText(text);
    return item;
}

static inline int imageResource(const ImageGzObject &image) {
    return reinterpret_cast<int>(image.data);
}

void *spawnGarageCarModel(void *car, int resources, int, int layout, int mode) {
    using namespace gt2k_menu;
    GaragePreviewLayout *rect = reinterpret_cast<GaragePreviewLayout *>(layout);
    ImageGzBuffer image(layout, reinterpret_cast<int>(findPageItemResourceTexture(resources, layout)));
    CarModelObject *model = new CarModelObject(imageResource(image), getCarPreviewManager(), 0, 0);
    model->angle = *reinterpret_cast<float *>(reinterpret_cast<char *>(car) + 528);
    char *parts = reinterpret_cast<char *>(car) + 16;
    image.attach(model);
    const char *wheel = carEntrySetting(reinterpret_cast<GarageEntryView *>(car));
    float h = rect->height;
    float w = rect->width;
    float y = 448.0f - (rect->y + h * 0.5f);
    float x = rect->x + w * 0.5f;
    MenuSpring *posX = &model->m_posX;
    MenuSpring *posY = &model->m_posY;
    posX->setPosition(x);
    posY->setPosition(y);
    model->m_scaleX = w;
    model->m_scaleY = h;
    *reinterpret_cast<float *>(reinterpret_cast<char *>(model) + 24) = rect->depth;
    model->mode = mode;
    model->setPreviewKey(garageCarCellName(reinterpret_cast<unsigned>(car)));
    reinterpret_cast<GarageWheelModel *>(model)->setWheelName(wheel);
    CarModelObject::View *view = &model->view;
    float centerY = posY->getPosition() * 0.5f;
    float halfHeight = model->m_scaleY * 0.5f;
    float centerX = posX->getPosition();
    float width = model->m_scaleX;
    view->x = centerX;
    view->y = centerY;
    view->width = width;
    view->height = halfHeight;
    setCarBodyColor(model, *reinterpret_cast<int *>(parts + 12));
    getSession()->currentCarBody = model;
    return model;
}

void *GarageCarInfoFormatter::spawnCurrentCarModel(int resources, int index, int layout, int mode) {
    GarageCarRecord *car = savedGarageSelectedCar(reinterpret_cast<unsigned int>(gt2k_game::getGameStatus()));
    if (car == 0) {
        getSession()->currentCarBody = 0;
        return 0;
    }
    setActiveStatusSlot(reinterpret_cast<unsigned int>(getSession()), reinterpret_cast<unsigned int>(car));
    getCarPreviewManager()->setEquipment(reinterpret_cast<const CarEquipmentState *>(car->info));
    return spawnGarageCarModel(car, resources, index, layout, mode);
}

void *GarageCarInfoFormatter::spawnWheelPageCar(int resources, int index, int layout, int mode) {
    return spawnGarageCarModel(focusedCar(), resources, index, layout, mode);
}

void *GarageCarInfoFormatter::spawnFocusedCar(int resources, int index, int layout, int mode) {
    return spawnGarageCarModel(focusedCar(), resources, index, layout, mode);
}

void *GarageCarInfoFormatter::spawnFocusedCarInBuyColor(int resources, int index, int layout, int mode) {
    GarageCarRecord *car = focusedCar();
    EntryCarSpec *spec = reinterpret_cast<EntryCarSpec *>(car->info);
    spec->setColorIndex(getSession()->buyColor);
    gt2k_menu::CarModelView *model = static_cast<gt2k_menu::CarModelView *>(
        spawnGarageCarModel(car, resources, index, layout, mode));
    model->drawReflection = 0;
    model->priority = 300.0f;
    return model;
}

namespace gt2k_menu {

Item *createSelectedCarItem(void *, PageResources *resources) {
    const char *name = garageCarCellName(reinterpret_cast<unsigned>(selection()->car));
    if (!name) return 0;
    ResourceGroup *group = resources->hiddenGroup();
    if (!group) return 0;
    ResourceChild *child = findChild(name, group);
    if (!child) return 0;
    void *data = findPageItemResourceTexture(reinterpret_cast<unsigned>(resources), reinterpret_cast<unsigned>(child));
    Item *item = new Item(reinterpret_cast<int>(child), reinterpret_cast<int>(data));
    return item;
}

// Gives the colour box the colours the car on show comes in, and their count.
const unsigned *carColorList(int *count) {
    *count = getCarPreviewManager()->getColorList();
    getCarPreviewManager()->setColorBox(g_colorBoxCache, 0x80000000);
    return reinterpret_cast<const unsigned *>(g_colorBoxCache);
}

void selectCarColor(void *, int colorIndex) {
    void *body = getSession()->currentCarBody;
    if (body != 0) {
        setCarBodyColor(body, colorIndex);
    }
    getSession()->buyColor = colorIndex;
}

void formatCarColorName(void *, char *out, int) {
    int color = focusedCarSpec()->colorIndex;
    const char *name = getCarPreviewManager()->getColorName(color);
    if (name[0] == '-') {
        strcpy(out, " ");
    } else {
        strcpy(out, name);
    }
}

void formatColorNameBox(void *, char *out, int) {
    int color = getSession()->buyColor;
    const char *name = getCarPreviewManager()->getColorName(color);
    if (name[0] == '-') {
        strcpy(out, " ");
    } else {
        strcpy(out, name);
    }
}

void *currentPageList(GtmodePageView *view) {
    return view->pages[view->pageIndex];
}

void formatFocusedPartsName(void *, char *out, int) {
    strcpy(out, alternateTuningPartLabel(getSession()->focusedPart));
}

// Never finished: prints filler text ending in "wheel" (EUC-JP).
void formatFocusedWheelName(void *, char *out, int) {
    pdistd::sprintf(out, "\xa4\xdb\xa4\xb2\xa4\xdb\xa4\xb2\xa5\xdb\xa5\xa4\xa1\xbc\xa5\xeb");
}

static inline void formatTuningPartPrice(char *out, int partId) {
    GarageCarRecord *car = savedGarageSelectedCar(reinterpret_cast<unsigned int>(gt2k_game::getGameStatus()));
    if (car) {
        unsigned char *eq = car->info;
        if (reinterpret_cast<const CarInformationFlags *>(eq)->test(partId)) {
            strcpy(out, g_partPurchasedLabel);
            return;
        }
        int price = reinterpret_cast<const CarParts *>(eq)->lookup(partId);
        if (price >= 0) {
            formatCreditsString(out, price);
            return;
        }
    }
    strcpy(out, "----");
}

void formatPriceMufSports(void *, char *out, int) { formatTuningPartPrice(out, 37); }
void formatPriceMufSemiRacing(void *, char *out, int) { formatTuningPartPrice(out, 38); }
void formatPriceMufRacing(void *, char *out, int) { formatTuningPartPrice(out, 39); }
void formatPriceCpuOn(void *, char *out, int) { formatTuningPartPrice(out, 9); }
void formatPricePtpOn(void *, char *out, int) { formatTuningPartPrice(out, 45); }
void formatPriceEgbOn(void *, char *out, int) { formatTuningPartPrice(out, 14); }
void formatPriceNat1(void *, char *out, int) { formatTuningPartPrice(out, 41); }
void formatPriceNat2(void *, char *out, int) { formatTuningPartPrice(out, 42); }
void formatPriceNat3(void *, char *out, int) { formatTuningPartPrice(out, 43); }
void formatPriceDspOn(void *, char *out, int) { formatTuningPartPrice(out, 11); }
void formatPriceTbk1(void *, char *out, int) { formatTuningPartPrice(out, 79); }
void formatPriceTbk2(void *, char *out, int) { formatTuningPartPrice(out, 80); }
void formatPriceTbk3(void *, char *out, int) { formatTuningPartPrice(out, 81); }
void formatPriceTbk4(void *, char *out, int) { formatTuningPartPrice(out, 82); }
void formatPriceIclSports(void *, char *out, int) { formatTuningPartPrice(out, 24); }
void formatPriceIclRacingBig(void *, char *out, int) { formatTuningPartPrice(out, 25); }
void formatPriceSusSports(void *, char *out, int) { formatTuningPartPrice(out, 51); }
void formatPriceSusSemiRacing(void *, char *out, int) { formatTuningPartPrice(out, 52); }
void formatPriceSusRacing(void *, char *out, int) { formatTuningPartPrice(out, 53); }
void formatPriceBktRacing(void *, char *out, int) { formatTuningPartPrice(out, 1); }
void formatPriceBblOn(void *, char *out, int) { formatTuningPartPrice(out, 3); }
void formatPriceTmsClose(void *, char *out, int) { formatTuningPartPrice(out, 20); }
void formatPriceTmsSuperClose(void *, char *out, int) { formatTuningPartPrice(out, 21); }
void formatPriceTmsVariable(void *, char *out, int) { formatTuningPartPrice(out, 22); }
void formatPriceCltHigh(void *, char *out, int) { formatTuningPartPrice(out, 5); }
void formatPriceCltTwin(void *, char *out, int) { formatTuningPartPrice(out, 6); }
void formatPriceCltTriple(void *, char *out, int) { formatTuningPartPrice(out, 7); }
void formatPriceFlyLight(void *, char *out, int) { formatTuningPartPrice(out, 16); }
void formatPriceFlyCrMo(void *, char *out, int) { formatTuningPartPrice(out, 17); }
void formatPriceFlyLightCrMo(void *, char *out, int) { formatTuningPartPrice(out, 18); }
void formatPricePrpOn(void *, char *out, int) { formatTuningPartPrice(out, 47); }
void formatPriceLsd1(void *, char *out, int) { formatTuningPartPrice(out, 31); }
void formatPriceLsd15(void *, char *out, int) { formatTuningPartPrice(out, 33); }
void formatPriceLsd2(void *, char *out, int) { formatTuningPartPrice(out, 32); }
void formatPriceLsdVariable(void *, char *out, int) { formatTuningPartPrice(out, 34); }
void formatPriceTirControl(void *, char *out, int) { formatTuningPartPrice(out, 65); }
void formatPriceTirDirt(void *, char *out, int) { formatTuningPartPrice(out, 66); }
void formatPriceTirSports(void *, char *out, int) { formatTuningPartPrice(out, 57); }
void formatPriceTirSuperHard(void *, char *out, int) { formatTuningPartPrice(out, 58); }
void formatPriceTirHard(void *, char *out, int) { formatTuningPartPrice(out, 59); }
void formatPriceTirMediumHard(void *, char *out, int) { formatTuningPartPrice(out, 60); }
void formatPriceTirMedium(void *, char *out, int) { formatTuningPartPrice(out, 61); }
void formatPriceTirMediumSoft(void *, char *out, int) { formatTuningPartPrice(out, 62); }
void formatPriceTirSoft(void *, char *out, int) { formatTuningPartPrice(out, 63); }
void formatPriceTirSuperSoft(void *, char *out, int) { formatTuningPartPrice(out, 64); }
void formatPriceWtr1(void *, char *out, int) { formatTuningPartPrice(out, 27); }
void formatPriceWtr2(void *, char *out, int) { formatTuningPartPrice(out, 28); }
void formatPriceWtr3(void *, char *out, int) { formatTuningPartPrice(out, 29); }
void formatPriceAycOn(void *, char *out, int) { formatTuningPartPrice(out, 35); }
void formatPriceTcsOn(void *, char *out, int) { formatTuningPartPrice(out, 55); }
void formatPriceSmsOn(void *, char *out, int) { formatTuningPartPrice(out, 84); }
void formatPriceVcdOn(void *, char *out, int) { formatTuningPartPrice(out, 86); }

void formatOilChangePrice(void *, char *out, int) {
    formatCreditsString(out, lookupServicePrice(getCourseDatabase(), "oil_change"));
}

void formatCarWashPrice(void *, char *out, int) {
    formatCreditsString(out, lookupServicePrice(getCourseDatabase(), "car_wash"));
}

void formatWheelPrice(void *, char *out, int) {
    formatCreditsString(out, lookupServicePrice(getCourseDatabase(), "wheel"));
}

Item *createRaceIcon(void *control, PageResources *resources) {
    (void)control;
    ResourceChild *child = resources->hiddenChild(selectedRaceName());
    if (child == 0) {
        return 0;
    }
    int texture = reinterpret_cast<int>(findPageItemResourceTexture(
        reinterpret_cast<unsigned int>(resources), reinterpret_cast<unsigned int>(child)));
    return new Item(reinterpret_cast<int>(child), texture);
}

} // namespace gt2k_menu

// A course that asks for it opens once the super license is complete.
int isCourseUnlocked(const char *name) {
    int superLicense = savedGarageHasSuperLicense(reinterpret_cast<unsigned int>(gt2k_game::getGameStatus()));
    int required = reinterpret_cast<const CourseCatalog *>(getCourseDatabase())->courseValue(name);
    return superLicense >= required;
}

namespace gt2k_menu {

Item *createCourseAvailability(GtModeLists *control, const void *resources, int, const void *rect) {
    ButtonList *list = control->lists[control->current];
    if (!list)
        return 0;
    int texture = reinterpret_cast<int>(findPageItemResourceTexture(
        reinterpret_cast<unsigned>(resources), reinterpret_cast<unsigned>(rect)));
    EventHider *hider = new EventHider(reinterpret_cast<int>(rect), texture, list, isCourseUnlocked);
    return hider;
}

/* Covers the plate of a course that is still locked. */
Item *createCoursePlate(GtModeLists *control, const void *resources, int index, const void *rect) {
    (void)index;
    ButtonList *list = control->lists[control->current];
    if (list) {
        const char *course = list->selectedPage();
        if (course && !isCourseUnlocked(course)) {
            return new Item("hide_plate", resources);
        }
    }
    int texture = reinterpret_cast<int>(findPageItemResourceTexture(
        reinterpret_cast<unsigned int>(resources), reinterpret_cast<unsigned int>(rect)));
    return new Item(reinterpret_cast<int>(rect), texture);
}

/* Covers the name of a course that is still locked. */
Item *createCourseText(GtModeLists *control, const void *resources, int index, const void *rect) {
    (void)index;
    ButtonList *list = control->lists[control->current];
    if (list) {
        const char *course = list->selectedPage();
        if (course && !isCourseUnlocked(course)) {
            return new Item("hide_text", resources);
        }
    }
    int texture = reinterpret_cast<int>(findPageItemResourceTexture(
        reinterpret_cast<unsigned int>(resources), reinterpret_cast<unsigned int>(rect)));
    return new Item(reinterpret_cast<int>(rect), texture);
}

Item *createEventStatus(GtModeLists *control, void *resources, int index, int rect) {
    (void)index;
    ButtonList *list = control->lists[control->current];
    if (list) {
        const char *course = list->selectedPage();
        if (course) {
            EventStatusObject *status = new EventStatusObject(rect, course, resources);
            return status;
        }
    }
    return 0;
}

EventStatusButtonObject *createButtonMark(EventMarkPage *page, void *resources, int, void *rect, int index) {
    unsigned char *list = page->lists[page->current];
    if (list) {
        pCell *cell = reinterpret_cast<pList *>(list + 0xb0)->at(index);
        EventEntry *entry = static_cast<EventEntry *>(cell);
        if (entry) {
            EventStatusButtonObject *mark = new EventStatusButtonObject(rect, entry, resources);
            return mark;
        }
    }
    return 0;
}

Arrow *createArrow(ArrowOwner *page, const void *a, int idx, const void *b, int flags) {
    (void)idx;
    ArrowList *list = page->lists[page->index];
    if (list != 0) {
        return new Arrow(flags, list, b, a);
    }
    return 0;
}

Item *createEventDescription(GtModeLists *control, void *resources, int index, void *rect) {
    (void)index;
    ButtonList *list = control->lists[control->current];
    if (list) {
        const char *event = list->selectedPage();
        if (event) {
            ScopedRaceDb view;
            if (view.select(carDatabaseKey(event))) {
                RaceDatabaseView *race = reinterpret_cast<RaceDatabaseView *>(&view);
                const char *category = raceCategoryName(race, race->categoryId);
                char text[64];
                pdistd::sprintf(text, "%s_doc", category);
                return new SteeringItem(text, resources, rect);
            }
        }
    }
    return 0;
}

Item *createEventTitle(GtModeLists *control, void *resources, int index, void *rect) {
    (void)index;
    ButtonList *list = control->lists[control->current];
    if (list) {
        const char *event = list->selectedPage();
        if (event) {
            ScopedRaceDb view;
            if (view.select(carDatabaseKey(event))) {
                RaceDatabaseView *race = reinterpret_cast<RaceDatabaseView *>(&view);
                const char *category = raceCategoryName(race, race->categoryId);
                return new SteeringItem(category, resources, rect);
            }
        }
    }
    return 0;
}

extern const LicenseLabels licenseConditions = {{
    "license_unlimited", "license_b", "license_a", "license_ib", "license_ia", "license_s", "license_dirt"
}};

Item *createLicenseCondition(void *control, void *resources, int index, void *rect) {
    (void)control;
    (void)index;
    const char *race = selectedRaceName();
    ScopedRaceDb view;
    if (!view.select(carDatabaseKey(race))) {
        return 0;
    }
    int license = raceRules(view)->license;
    LicenseLabels labels;
    labels = licenseConditions;
    const char *name = labels.names[license];
    SteeringItem *item = new SteeringItem(name, resources, rect);
    int allowed = 0;
    switch (license) {
    case 0: allowed = 1; break;
    case 1: allowed = reinterpret_cast<gt2k_game::GameStatusRecordsView *>(gameStatus())->licenseRecords.complete(0, 0); break;
    case 2: allowed = reinterpret_cast<gt2k_game::GameStatusRecordsView *>(gameStatus())->licenseRecords.complete(1, 0); break;
    case 3: allowed = reinterpret_cast<gt2k_game::GameStatusRecordsView *>(gameStatus())->licenseRecords.complete(2, 0); break;
    case 4: allowed = reinterpret_cast<gt2k_game::GameStatusRecordsView *>(gameStatus())->licenseRecords.complete(3, 0); break;
    case 5: allowed = reinterpret_cast<gt2k_game::GameStatusRecordsView *>(gameStatus())->licenseRecords.complete(4, 0); break;
    case 6: allowed = reinterpret_cast<gt2k_game::GameStatusRecordsView *>(gameStatus())->licenseRecords.complete(5, 0); break;
    }
    if (!allowed) {
        item->m_color = DISABLED_ITEM_COLOR;
    }
    return item;
}

Item *createPowerCondition(void *control, void *resources, int index, void *rect) {
    (void)control;
    (void)index;
    const char *race = selectedRaceName();
    ScopedRaceDb view;
    view.select(carDatabaseKey(race));
    char text[128];
    const int limit = 0;
    if (limit != 0) {
        pdistd::sprintf(text, "%d %s", limit, raceUnits.powerLabel());
    }
    SteeringItem *item = new SteeringItem("power_unlimited", resources, rect);
    if (currentCar() == 0) {
        item->m_color = DISABLED_ITEM_COLOR;
    }
    return item;
}

Item *createTuningCondition(void *, void *resources, int, void *rect) {
    const char *race = selectedRaceName();
    ScopedRaceDb view;
    view.select(carDatabaseKey(race));
    int tuning = raceRules(view)->tuning;
    const char *names[] = {"tuning_unlimited", "tuning_racing", "tuning_tuned", "tuning_normal"};
    const char *name = names[tuning];
    SteeringItem *item = new SteeringItem(name, resources, rect);
    int allowed = 0;
    unsigned char *car = currentCar();
    if (car) {
        switch (tuning) {
        case 0: allowed = 1; break;
        case 1: if (*reinterpret_cast<unsigned short *>(car + 32)) allowed = 1; break;
        case 2: if (failsStockRegulation(reinterpret_cast<const EntryCarSpec *>(car + 16))) allowed = 1; break;
        case 3:
            car += 16;
            if (!*reinterpret_cast<unsigned short *>(car + 16) && !failsStockRegulation(reinterpret_cast<const EntryCarSpec *>(car)))
                allowed = 1;
            break;
        }
    }
    if (!allowed) item->m_color = DISABLED_ITEM_COLOR;
    return item;
}

extern const DriveLabels drivetrainConditions = {{
    "drive_unlimited", "drive_ff", "drive_fr", "drive_4wd", "drive_mr", "drive_rr"
}};

Item *createDrivetrainCondition(void *control, void *resources, int index, void *rect) {
    (void)control;
    (void)index;
    const char *race = selectedRaceName();
    ScopedRaceDb view;
    view.select(carDatabaseKey(race));
    int layout = raceRules(view)->drivetrain;
    DriveLabels labels;
    labels = drivetrainConditions;
    const char *name = labels.names[layout];
    SteeringItem *item = new SteeringItem(name, resources, rect);
    int allowed = 0;
    unsigned char *car = currentCar();
    if (car) {
        switch (layout) {
        case 0: allowed = 1; break;
        case 1: allowed = equipmentVcdValue20(reinterpret_cast<const EquipmentRecords *>(car + 16)) == 1; break;
        case 2: allowed = equipmentVcdValue20(reinterpret_cast<const EquipmentRecords *>(car + 16)) == 0; break;
        case 3: allowed = equipmentVcdValue20(reinterpret_cast<const EquipmentRecords *>(car + 16)) == 2; break;
        case 4: allowed = equipmentVcdValue20(reinterpret_cast<const EquipmentRecords *>(car + 16)) == 3; break;
        case 5: allowed = equipmentVcdValue20(reinterpret_cast<const EquipmentRecords *>(car + 16)) == 4; break;
        }
    }
    if (!allowed) {
        item->m_color = DISABLED_ITEM_COLOR;
    }
    return item;
}

Item *createAspirationCondition(void *control, void *resources, int index, void *rect) {
    (void)control;
    (void)index;
    const char *race = selectedRaceName();
    ScopedRaceDb view;
    view.select(carDatabaseKey(race));
    int aspiration = raceRules(view)->aspiration;
    const char *names[3] = {"aspiration_unlimited", "aspiration_na", "aspiration_turbo"};
    const char *name = names[aspiration];
    SteeringItem *item = new SteeringItem(name, resources, rect);
    int allowed = 0;
    unsigned char *car = currentCar();
    if (car) {
        switch (aspiration) {
        case 0: allowed = 1; break;
        case 1:
            if (!hasTurbine(reinterpret_cast<EntryParts *>(car + 16))) {
                allowed = 1;
            }
            break;
        case 2:
            if (hasTurbine(reinterpret_cast<EntryParts *>(car + 16))) {
                allowed = 1;
            }
            break;
        }
    }
    if (!allowed) {
        item->m_color = DISABLED_ITEM_COLOR;
    }
    return item;
}

extern const TireLabels tireConditions = {{
    "tire_0", "tire_1", "tire_2", "tire_3", "tire_4", "tire_5", "tire_6", "tire_7", "tire_8", "tire_dirt"
}};

Item *createTireCondition(void *, void *resources, int, void *rect) {
    const char *race = selectedRaceName();
    ScopedRaceDb view;
    view.select(carDatabaseKey(race));
    int tires = raceRules(view)->tires;
    TireLabels labels;
    labels = tireConditions;
    const char *name = labels.names[tires];
    SteeringItem *item = new SteeringItem(name, resources, rect);
    int allowed = 0;
    unsigned char *car = currentCar();
    if (car) {
        void *parts = car + 16;
        unsigned long key = carDatabaseKey(race);
        RegurationResult result = checkRegulations(key, parts);
        allowed = result.flags[0];
        allowed ^= 1;
    }
    if (!allowed) item->m_color = DISABLED_ITEM_COLOR;
    return item;
}

Item *createCarCondition(void *, void *resources, int, void *rect) {
    const char *race = selectedRaceName();
    ScopedRaceDb view;
    view.select(carDatabaseKey(race));
    int count = raceCarCount(reinterpret_cast<const RaceDatabaseView *>(&view));
    const char *names[] = {"car_unlimited", "car_limited"};
    const char *name = names[count != 0];
    SteeringItem *item = new SteeringItem(name, resources, rect);
    int allowed = 0;
    unsigned char *car = currentCar();
    if (car) {
        unsigned long key = *reinterpret_cast<unsigned long *>(car + 16);
        if (!count) allowed = 1;
        else {
            int i;
            for (i = 0; i < count; ++i) {
                if (key == racePrizeCarId(reinterpret_cast<const RaceDatabaseView *>(&view), i)) break;
            }
            allowed = i < count;
        }
    }
    if (!allowed) item->m_color = DISABLED_ITEM_COLOR;
    return item;
}

extern const LicenseLabels licenseAbbreviations = {{"error", "B", "A", "IB", "IA", "S", "DIRT"}};

Item *createLicenseNeeded(void *control, void *resources, int index, void *rect) {
    (void)control;
    (void)index;
    const char *race = selectedRaceName();
    ScopedRaceDb view;
    view.select(carDatabaseKey(race));
    int license = raceRules(view)->license;
    LicenseLabels labels;
    labels = licenseAbbreviations;
    const char *name = labels.names[license];
    return new SteeringItem(name, resources, rect);
}

void formatSpecAspiration(void *, char *out, int) {
    strcpy(out, getEntryAspirationName(focusedCarSpec()));
}

} // namespace gt2k_menu

void GarageCarInfoFormatter::formatSpecDisplacement(char *out) {
    FORMAT_DISPLACEMENT(out, focusedCar());
}

namespace gt2k_menu {

void formatSpecDriveType(void *, char *out, int) {
    strcpy(out, getEntryDriveTypeName(focusedCarSpec()));
}

void formatSpecEngineType(void *, char *out, int) {
    void *spec = focusedCarSpec();
    pdistd::sprintf(out, "%s %s", entryEngineTypeFirst(spec), entryEngineTypeSecond(spec));
}

} // namespace gt2k_menu

void GarageCarInfoFormatter::formatSpecHeight(char *out) {
    const void *spec = focusedCar()->info;
    pdistd::sprintf(out, "%d mm", CAR_HEIGHT_MM(spec));
}

void GarageCarInfoFormatter::formatSpecLength(char *out) {
    const void *spec = focusedCar()->info;
    pdistd::sprintf(out, "%d mm", CAR_LENGTH_MM(spec));
}

namespace gt2k_menu {

void formatSpecMaxPower(void *, char *out, int) {
    FORMAT_SPEC_POWER_BODY(out);
}

void formatSpecMaxPowerReal(void *, char *out, int) {
    int power;
    int rpm;
    carEntryPower(reinterpret_cast<GarageCarEntry *>(getSession()->currentCar), &power, &rpm);
    FORMAT_ENTRY_POWER(out, power, rpm);
}

void formatSpecMaxTorque(void *, char *out, int) {
    FORMAT_SPEC_TORQUE_BODY(out);
}

void formatSpecMaxTorqueReal(void *, char *out, int) {
    int rpm;
    int torque = showRoomCar()->peakTorque(&rpm, ShowRoomDkgm, 0);
    FORMAT_SHOWROOM_TORQUE(out, torque, rpm);
}

void formatPowerWeightRatio(void *, char *out, int) {
    int rpm;
    int power = showRoomCar()->peakPower(&rpm, ShowRoomPs, 1);
    float weight = (float)showRoomCar()->massKg();
    formatTextBuffer(out, "%.3t", (int)((weight / (float)power) * 1000.0f));
}

void formatPowerWeightRatioReal(void *, char *out, int) {
    int rpm;
    int power = showRoomCar()->peakPower(&rpm, ShowRoomPs, 0);
    float weight = (float)showRoomCar()->massKg();
    formatTextBuffer(out, "%.3t", (int)((weight / (float)power) * 1000.0f));
}

void formatTorqueWeightRatio(void *, char *out, int) {
    int rpm;
    int torque = showRoomCar()->peakTorque(&rpm, ShowRoomDkgm, 1);
    float weight = (float)showRoomCar()->massKg();
    formatTextBuffer(out, "%.3t", (int)(((weight / (float)torque) * 0.1f) * 1000.0f));
}

void formatTorqueWeightRatioReal(void *, char *out, int) {
    int rpm;
    int torque = showRoomCar()->peakTorque(&rpm, ShowRoomDkgm, 0);
    float weight = (float)showRoomCar()->massKg();
    formatTextBuffer(out, "%.3t", (int)(((weight / (float)torque) * 0.1f) * 1000.0f));
}

void formatTreadFront(void *, char *out, int) {
    ShowRoomCar *car = showRoomCar();
    pdistd::sprintf(out, "%d mm", (int)car->trackMm(0));
}

void formatTreadRear(void *, char *out, int) {
    ShowRoomCar *car = showRoomCar();
    pdistd::sprintf(out, "%d mm", (int)car->trackMm(1));
}

void formatWeight(void *, char *out, int) {
    ShowRoomCar *car = showRoomCar();
    pdistd::sprintf(out, "%d kg", (int)car->massKg());
}

} // namespace gt2k_menu

void GarageCarInfoFormatter::formatSpecWheelBase(char *out) {
    const void *spec = focusedCar()->info;
    pdistd::sprintf(out, "%d mm", CAR_WHEEL_BASE_MM(spec));
}

void GarageCarInfoFormatter::formatSpecWidth(char *out) {
    const void *spec = focusedCar()->info;
    pdistd::sprintf(out, "%d mm", CAR_WIDTH_MM(spec));
}

namespace gt2k_menu {

void formatPrize1st(void *, char *out, int) { formatRacePrize(out, 0); }
void formatPrize2nd(void *, char *out, int) { formatRacePrize(out, 1); }
void formatPrize3rd(void *, char *out, int) { formatRacePrize(out, 2); }
void formatPrize4th(void *, char *out, int) { formatRacePrize(out, 3); }
void formatPrize5th(void *, char *out, int) { formatRacePrize(out, 4); }
void formatPrize6th(void *, char *out, int) { formatRacePrize(out, 5); }

} // namespace gt2k_menu

unsigned long ignoreControlPageEvent(unsigned int controlAddr) {
    resetReplayOwner(reinterpret_cast<void *>(controlAddr + 740), 1);
    return 0;
}

namespace gt2k_menu {

TwoChildItem *createCylinder(OilChangePanel *page, const void *resources, int, const void *layout) {
    PageManagerOps *owner = reinterpret_cast<PageManagerOps *>(&page->base.m_pages);
    float wear = getSession()->currentCar->engine.oilWear();
    TwoChildItem *item = new TwoChildItem(owner, wear, layout, resources);
    page->base.m_oilCylinder = reinterpret_cast<OilChangeCylinderFlags *>(item);
    return item;
}

} // namespace gt2k_menu

#include "core/menu/decay_item.h"

namespace gt2k_menu {

Item *createSubItem(const void *unused, const void *arg, const void *unused2, const void *data) {
    (void)unused;
    (void)unused2;
    return new DecayItem(data, arg);
}

Item *createCarNameItem(void *control, void *resources, int index, void *rect) {
    (void)control;
    (void)index;
    unsigned char *car = currentCar();
    if (car == 0) {
        return 0;
    }
    const char *name = reinterpret_cast<const char *>(
        queryEquipmentValueB(reinterpret_cast<const EntryCarSpec *>(car + 16)));
    if (name == 0) {
        return 0;
    }
    return new SteeringItem(name, resources, rect);
}

} // namespace gt2k_menu

int GarageCarInfoFormatter::hasCurrentGarageCar() {
    return savedGarageSelectedCar(reinterpret_cast<unsigned int>(gt2k_game::getGameStatus())) != 0;
}

extern "C" {
void cb_formatCarCount(void *page, char *out) __asm__("formatCarCount__22GarageCarInfoFormatterPc");
void cb_formatCurrentCarModel(void *page, char *out) __asm__("formatCurrentCarModel__22GarageCarInfoFormatterPc");
void cb_formatCurrentCarModelAndLabel(void *page, char *out) __asm__("formatCurrentCarModelAndLabel__22GarageCarInfoFormatterPc");
void cb_formatCurrentCarPower(void *page, char *out) __asm__("formatCurrentCarPower__22GarageCarInfoFormatterPc");
void cb_formatFocusedCarDriveType(void *page, char *out) __asm__("formatFocusedCarDriveType__22GarageCarInfoFormatterPc");
void cb_formatFocusedCarMileage(void *page, char *out) __asm__("formatFocusedCarMileage__22GarageCarInfoFormatterPc");
void cb_formatPreviousCarPower(void *page, char *out) __asm__("formatPreviousCarPower__22GarageCarInfoFormatterPc");
void cb_formatShowRoomPeakPower(void *page, char *out) __asm__("formatShowRoomPeakPower__22GarageCarInfoFormatterPc");
void cb_formatShowRoomPeakTorque(void *page, char *out) __asm__("formatShowRoomPeakTorque__22GarageCarInfoFormatterPc");
void cb_formatSpecDisplacement(void *page, char *out) __asm__("formatSpecDisplacement__22GarageCarInfoFormatterPc");
void cb_formatSpecHeight(void *page, char *out) __asm__("formatSpecHeight__22GarageCarInfoFormatterPc");
void cb_formatSpecLength(void *page, char *out) __asm__("formatSpecLength__22GarageCarInfoFormatterPc");
void cb_formatSpecWheelBase(void *page, char *out) __asm__("formatSpecWheelBase__22GarageCarInfoFormatterPc");
void cb_formatSpecWidth(void *page, char *out) __asm__("formatSpecWidth__22GarageCarInfoFormatterPc");
void cb_formatTotalDistance(void *page, char *out) __asm__("formatTotalDistance__22GarageCarInfoFormatterPc");
void *cb_spawnCurrentCarModel(void *page, int resources, int index, int layout, int mode) __asm__("spawnCurrentCarModel__22GarageCarInfoFormatteriiii");
void *cb_spawnFocusedCar(void *page, int resources, int index, int layout, int mode) __asm__("spawnFocusedCar__22GarageCarInfoFormatteriiii");
void *cb_spawnFocusedCarInBuyColor(void *page, int resources, int index, int layout, int mode) __asm__("spawnFocusedCarInBuyColor__22GarageCarInfoFormatteriiii");
void *cb_spawnWheelPageCar(void *page, int resources, int index, int layout, int mode) __asm__("spawnWheelPageCar__22GarageCarInfoFormatteriiii");
}

namespace gt2k_menu {

// Animation script for event panel fade, followed by the 8-byte-aligned
// widget record name strings in retail .rodata order.
struct EventPanelFadeData {
    MenuCommand commands[2];
};

extern const EventPanelFadeData eventPanelFadeAnimation;
const EventPanelFadeData eventPanelFadeAnimation = {
    {
        { MenuCommand::Fade, { 0 }, 0, 0, { -2.0f / 3.0f, 1.5f }, 1 },
        { MenuCommand::Kill, { 0 }, 0, 0, { 0.0f }, 1 },
    },
};

} // namespace gt2k_menu

struct ShortRecordKey { char s[16]; };
struct LongRecordKey { char s[24]; };
extern const ShortRecordKey kGtmodeRec_arrow_dec __attribute__((aligned(8))) = { "arrow_dec" };
extern const ShortRecordKey kGtmodeRec_arrow_inc __attribute__((aligned(8))) = { "arrow_inc" };
extern const ShortRecordKey kGtmodeRec_car_buy_price __attribute__((aligned(8))) = { "car_buy_price" };
extern const ShortRecordKey kGtmodeRec_car_color_box __attribute__((aligned(8))) = { "car_color_box" };
extern const ShortRecordKey kGtmodeRec_car_color_name __attribute__((aligned(8))) = { "car_color_name" };
extern const LongRecordKey kGtmodeRec_car_current_torque __attribute__((aligned(8))) = { "car_current_torque" };
extern const ShortRecordKey kGtmodeRec_car_drive_type __attribute__((aligned(8))) = { "car_drive_type" };
extern const ShortRecordKey kGtmodeRec_car_kilometrage __attribute__((aligned(8))) = { "car_kilometrage" };
extern const ShortRecordKey kGtmodeRec_car_logo __attribute__((aligned(8))) = { "car_logo" };
extern const ShortRecordKey kGtmodeRec_car_max_power __attribute__((aligned(8))) = { "car_max_power" };
extern const ShortRecordKey kGtmodeRec_car_max_torque __attribute__((aligned(8))) = { "car_max_torque" };
extern const LongRecordKey kGtmodeRec_car_previous_torque __attribute__((aligned(8))) = { "car_previous_torque" };
extern const ShortRecordKey kGtmodeRec_car_render_buy __attribute__((aligned(8))) = { "car_render_buy" };
extern const LongRecordKey kGtmodeRec_car_render_car_wash __attribute__((aligned(8))) = { "car_render_car_wash" };
extern const ShortRecordKey kGtmodeRec_car_render_from __attribute__((aligned(8))) = { "car_render_from" };
extern const LongRecordKey kGtmodeRec_car_render_garage __attribute__((aligned(8))) = { "car_render_garage" };
extern const ShortRecordKey kGtmodeRec_car_render_mine __attribute__((aligned(8))) = { "car_render_mine" };
extern const LongRecordKey kGtmodeRec_car_render_mine_side __attribute__((aligned(8))) = { "car_render_mine_side" };
extern const LongRecordKey kGtmodeRec_car_render_oil_change __attribute__((aligned(8))) = { "car_render_oil_change" };
extern const ShortRecordKey kGtmodeRec_car_render_shop __attribute__((aligned(8))) = { "car_render_shop" };
extern const LongRecordKey kGtmodeRec_car_render_wheel __attribute__((aligned(8))) = { "car_render_wheel" };
extern const LongRecordKey kGtmodeRec_car_render_wheel_shop __attribute__((aligned(8))) = { "car_render_wheel_shop" };
extern const ShortRecordKey kGtmodeRec_car_sell_price __attribute__((aligned(8))) = { "car_sell_price" };
extern const ShortRecordKey kGtmodeRec_car_weight __attribute__((aligned(8))) = { "car_weight" };
extern const ShortRecordKey kGtmodeRec_color_name_box __attribute__((aligned(8))) = { "color_name_box" };
extern const LongRecordKey kGtmodeRec_disp_license_cup_a1 __attribute__((aligned(8))) = { "disp_license_cup_a1" };
extern const LongRecordKey kGtmodeRec_disp_license_cup_a2 __attribute__((aligned(8))) = { "disp_license_cup_a2" };
extern const LongRecordKey kGtmodeRec_disp_license_cup_a3 __attribute__((aligned(8))) = { "disp_license_cup_a3" };
extern const LongRecordKey kGtmodeRec_disp_license_cup_a4 __attribute__((aligned(8))) = { "disp_license_cup_a4" };
extern const LongRecordKey kGtmodeRec_disp_license_cup_a5 __attribute__((aligned(8))) = { "disp_license_cup_a5" };
extern const LongRecordKey kGtmodeRec_disp_license_cup_a6 __attribute__((aligned(8))) = { "disp_license_cup_a6" };
extern const LongRecordKey kGtmodeRec_disp_license_cup_a7 __attribute__((aligned(8))) = { "disp_license_cup_a7" };
extern const LongRecordKey kGtmodeRec_disp_license_cup_a8 __attribute__((aligned(8))) = { "disp_license_cup_a8" };
extern const LongRecordKey kGtmodeRec_disp_license_cup_b1 __attribute__((aligned(8))) = { "disp_license_cup_b1" };
extern const LongRecordKey kGtmodeRec_disp_license_cup_b2 __attribute__((aligned(8))) = { "disp_license_cup_b2" };
extern const LongRecordKey kGtmodeRec_disp_license_cup_b3 __attribute__((aligned(8))) = { "disp_license_cup_b3" };
extern const LongRecordKey kGtmodeRec_disp_license_cup_b4 __attribute__((aligned(8))) = { "disp_license_cup_b4" };
extern const LongRecordKey kGtmodeRec_disp_license_cup_b5 __attribute__((aligned(8))) = { "disp_license_cup_b5" };
extern const LongRecordKey kGtmodeRec_disp_license_cup_b6 __attribute__((aligned(8))) = { "disp_license_cup_b6" };
extern const LongRecordKey kGtmodeRec_disp_license_cup_b7 __attribute__((aligned(8))) = { "disp_license_cup_b7" };
extern const LongRecordKey kGtmodeRec_disp_license_cup_b8 __attribute__((aligned(8))) = { "disp_license_cup_b8" };
extern const LongRecordKey kGtmodeRec_disp_license_cup_ia1 __attribute__((aligned(8))) = { "disp_license_cup_ia1" };
extern const LongRecordKey kGtmodeRec_disp_license_cup_ia2 __attribute__((aligned(8))) = { "disp_license_cup_ia2" };
extern const LongRecordKey kGtmodeRec_disp_license_cup_ia3 __attribute__((aligned(8))) = { "disp_license_cup_ia3" };
extern const LongRecordKey kGtmodeRec_disp_license_cup_ia4 __attribute__((aligned(8))) = { "disp_license_cup_ia4" };
extern const LongRecordKey kGtmodeRec_disp_license_cup_ia5 __attribute__((aligned(8))) = { "disp_license_cup_ia5" };
extern const LongRecordKey kGtmodeRec_disp_license_cup_ia6 __attribute__((aligned(8))) = { "disp_license_cup_ia6" };
extern const LongRecordKey kGtmodeRec_disp_license_cup_ia7 __attribute__((aligned(8))) = { "disp_license_cup_ia7" };
extern const LongRecordKey kGtmodeRec_disp_license_cup_ia8 __attribute__((aligned(8))) = { "disp_license_cup_ia8" };
extern const LongRecordKey kGtmodeRec_disp_license_cup_ib1 __attribute__((aligned(8))) = { "disp_license_cup_ib1" };
extern const LongRecordKey kGtmodeRec_disp_license_cup_ib2 __attribute__((aligned(8))) = { "disp_license_cup_ib2" };
extern const LongRecordKey kGtmodeRec_disp_license_cup_ib3 __attribute__((aligned(8))) = { "disp_license_cup_ib3" };
extern const LongRecordKey kGtmodeRec_disp_license_cup_ib4 __attribute__((aligned(8))) = { "disp_license_cup_ib4" };
extern const LongRecordKey kGtmodeRec_disp_license_cup_ib5 __attribute__((aligned(8))) = { "disp_license_cup_ib5" };
extern const LongRecordKey kGtmodeRec_disp_license_cup_ib6 __attribute__((aligned(8))) = { "disp_license_cup_ib6" };
extern const LongRecordKey kGtmodeRec_disp_license_cup_ib7 __attribute__((aligned(8))) = { "disp_license_cup_ib7" };
extern const LongRecordKey kGtmodeRec_disp_license_cup_ib8 __attribute__((aligned(8))) = { "disp_license_cup_ib8" };
extern const LongRecordKey kGtmodeRec_disp_license_cup_r1 __attribute__((aligned(8))) = { "disp_license_cup_r1" };
extern const LongRecordKey kGtmodeRec_disp_license_cup_r2 __attribute__((aligned(8))) = { "disp_license_cup_r2" };
extern const LongRecordKey kGtmodeRec_disp_license_cup_r3 __attribute__((aligned(8))) = { "disp_license_cup_r3" };
extern const LongRecordKey kGtmodeRec_disp_license_cup_r4 __attribute__((aligned(8))) = { "disp_license_cup_r4" };
extern const LongRecordKey kGtmodeRec_disp_license_cup_r5 __attribute__((aligned(8))) = { "disp_license_cup_r5" };
extern const LongRecordKey kGtmodeRec_disp_license_cup_r6 __attribute__((aligned(8))) = { "disp_license_cup_r6" };
extern const LongRecordKey kGtmodeRec_disp_license_cup_r7 __attribute__((aligned(8))) = { "disp_license_cup_r7" };
extern const LongRecordKey kGtmodeRec_disp_license_cup_r8 __attribute__((aligned(8))) = { "disp_license_cup_r8" };
extern const LongRecordKey kGtmodeRec_disp_license_cup_s1 __attribute__((aligned(8))) = { "disp_license_cup_s1" };
extern const LongRecordKey kGtmodeRec_disp_license_cup_s2 __attribute__((aligned(8))) = { "disp_license_cup_s2" };
extern const LongRecordKey kGtmodeRec_disp_license_cup_s3 __attribute__((aligned(8))) = { "disp_license_cup_s3" };
extern const LongRecordKey kGtmodeRec_disp_license_cup_s4 __attribute__((aligned(8))) = { "disp_license_cup_s4" };
extern const LongRecordKey kGtmodeRec_disp_license_cup_s5 __attribute__((aligned(8))) = { "disp_license_cup_s5" };
extern const LongRecordKey kGtmodeRec_disp_license_cup_s6 __attribute__((aligned(8))) = { "disp_license_cup_s6" };
extern const LongRecordKey kGtmodeRec_disp_license_cup_s7 __attribute__((aligned(8))) = { "disp_license_cup_s7" };
extern const LongRecordKey kGtmodeRec_disp_license_cup_s8 __attribute__((aligned(8))) = { "disp_license_cup_s8" };
extern const ShortRecordKey kGtmodeRec_disp_ps_after __attribute__((aligned(8))) = { "disp_ps_after" };
extern const ShortRecordKey kGtmodeRec_disp_ps_befor __attribute__((aligned(8))) = { "disp_ps_befor" };
extern const LongRecordKey kGtmodeRec_disp_time_bronze __attribute__((aligned(8))) = { "disp_time_bronze" };
extern const ShortRecordKey kGtmodeRec_disp_time_gold __attribute__((aligned(8))) = { "disp_time_gold" };
extern const LongRecordKey kGtmodeRec_disp_time_silver __attribute__((aligned(8))) = { "disp_time_silver" };
extern const LongRecordKey kGtmodeRec_event_course_doc __attribute__((aligned(8))) = { "event_course_doc" };
extern const LongRecordKey kGtmodeRec_event_course_logo __attribute__((aligned(8))) = { "event_course_logo" };
extern const ShortRecordKey kGtmodeRec_event_flyer __attribute__((aligned(8))) = { "event_flyer" };
extern const ShortRecordKey kGtmodeRec_event_hide __attribute__((aligned(8))) = { "event_hide" };
extern const ShortRecordKey kGtmodeRec_event_status __attribute__((aligned(8))) = { "event_status" };
extern const LongRecordKey kGtmodeRec_event_status_button01 __attribute__((aligned(8))) = { "event_status_button01" };
extern const LongRecordKey kGtmodeRec_event_status_button02 __attribute__((aligned(8))) = { "event_status_button02" };
extern const LongRecordKey kGtmodeRec_event_status_button03 __attribute__((aligned(8))) = { "event_status_button03" };
extern const LongRecordKey kGtmodeRec_event_status_button04 __attribute__((aligned(8))) = { "event_status_button04" };
extern const LongRecordKey kGtmodeRec_event_status_button05 __attribute__((aligned(8))) = { "event_status_button05" };
extern const LongRecordKey kGtmodeRec_event_status_button06 __attribute__((aligned(8))) = { "event_status_button06" };
extern const LongRecordKey kGtmodeRec_event_status_button07 __attribute__((aligned(8))) = { "event_status_button07" };
extern const LongRecordKey kGtmodeRec_event_status_button08 __attribute__((aligned(8))) = { "event_status_button08" };
extern const LongRecordKey kGtmodeRec_event_status_button09 __attribute__((aligned(8))) = { "event_status_button09" };
extern const LongRecordKey kGtmodeRec_event_status_button10 __attribute__((aligned(8))) = { "event_status_button10" };
extern const LongRecordKey kGtmodeRec_event_status_button11 __attribute__((aligned(8))) = { "event_status_button11" };
extern const ShortRecordKey kGtmodeRec_event_text __attribute__((aligned(8))) = { "event_text" };
extern const ShortRecordKey kGtmodeRec_focused_carname __attribute__((aligned(8))) = { "focused_carname" };
extern const LongRecordKey kGtmodeRec_focused_partsname __attribute__((aligned(8))) = { "focused_partsname" };
extern const LongRecordKey kGtmodeRec_focused_wheel_name __attribute__((aligned(8))) = { "focused_wheel_name" };
extern const ShortRecordKey kGtmodeRec_goods_car_price __attribute__((aligned(8))) = { "goods_car_price" };
extern const ShortRecordKey kGtmodeRec_ignore_control __attribute__((aligned(8))) = { "ignore_control" };
extern const ShortRecordKey kGtmodeRec_is_ride_car __attribute__((aligned(8))) = { "is_ride_car" };
extern const LongRecordKey kGtmodeRec_license_car_name __attribute__((aligned(8))) = { "license_car_name" };
extern const LongRecordKey kGtmodeRec_license_launch_speed __attribute__((aligned(8))) = { "license_launch_speed" };
extern const ShortRecordKey kGtmodeRec_license_mark __attribute__((aligned(8))) = { "license_mark" };
extern const LongRecordKey kGtmodeRec_license_mark_rally __attribute__((aligned(8))) = { "license_mark_rally" };
extern const ShortRecordKey kGtmodeRec_need_license __attribute__((aligned(8))) = { "need_license" };
extern const LongRecordKey kGtmodeRec_oil_change_cylinder __attribute__((aligned(8))) = { "oil_change_cylinder" };
extern const ShortRecordKey kGtmodeRec_price_ayc_on __attribute__((aligned(8))) = { "price_ayc_on" };
extern const ShortRecordKey kGtmodeRec_price_bbl_on __attribute__((aligned(8))) = { "price_bbl_on" };
extern const LongRecordKey kGtmodeRec_price_bkt_racing __attribute__((aligned(8))) = { "price_bkt_racing" };
extern const ShortRecordKey kGtmodeRec_price_car_wash __attribute__((aligned(8))) = { "price_car_wash" };
extern const ShortRecordKey kGtmodeRec_price_clt_high __attribute__((aligned(8))) = { "price_clt_high" };
extern const LongRecordKey kGtmodeRec_price_clt_triple __attribute__((aligned(8))) = { "price_clt_triple" };
extern const ShortRecordKey kGtmodeRec_price_clt_twin __attribute__((aligned(8))) = { "price_clt_twin" };
extern const ShortRecordKey kGtmodeRec_price_cpu_on __attribute__((aligned(8))) = { "price_cpu_on" };
extern const ShortRecordKey kGtmodeRec_price_dsp_on __attribute__((aligned(8))) = { "price_dsp_on" };
extern const ShortRecordKey kGtmodeRec_price_egb_on __attribute__((aligned(8))) = { "price_egb_on" };
extern const ShortRecordKey kGtmodeRec_price_fly_cr_mo __attribute__((aligned(8))) = { "price_fly_cr_mo" };
extern const ShortRecordKey kGtmodeRec_price_fly_light __attribute__((aligned(8))) = { "price_fly_light" };
extern const LongRecordKey kGtmodeRec_price_fly_light_cr_mo __attribute__((aligned(8))) = { "price_fly_light_cr_mo" };
extern const LongRecordKey kGtmodeRec_price_icl_racing_big __attribute__((aligned(8))) = { "price_icl_racing_big" };
extern const LongRecordKey kGtmodeRec_price_icl_sports __attribute__((aligned(8))) = { "price_icl_sports" };
extern const ShortRecordKey kGtmodeRec_price_lsd_1 __attribute__((aligned(8))) = { "price_lsd_1" };
extern const ShortRecordKey kGtmodeRec_price_lsd_15 __attribute__((aligned(8))) = { "price_lsd_15" };
extern const ShortRecordKey kGtmodeRec_price_lsd_2 __attribute__((aligned(8))) = { "price_lsd_2" };
extern const LongRecordKey kGtmodeRec_price_lsd_variable __attribute__((aligned(8))) = { "price_lsd_variable" };
extern const LongRecordKey kGtmodeRec_price_muf_racing __attribute__((aligned(8))) = { "price_muf_racing" };
extern const LongRecordKey kGtmodeRec_price_muf_semi_racing __attribute__((aligned(8))) = { "price_muf_semi_racing" };
extern const LongRecordKey kGtmodeRec_price_muf_sports __attribute__((aligned(8))) = { "price_muf_sports" };
extern const ShortRecordKey kGtmodeRec_price_nat_1 __attribute__((aligned(8))) = { "price_nat_1" };
extern const ShortRecordKey kGtmodeRec_price_nat_2 __attribute__((aligned(8))) = { "price_nat_2" };
extern const ShortRecordKey kGtmodeRec_price_nat_3 __attribute__((aligned(8))) = { "price_nat_3" };
extern const LongRecordKey kGtmodeRec_price_oil_change __attribute__((aligned(8))) = { "price_oil_change" };
extern const ShortRecordKey kGtmodeRec_price_prp_on __attribute__((aligned(8))) = { "price_prp_on" };
extern const ShortRecordKey kGtmodeRec_price_ptp_on __attribute__((aligned(8))) = { "price_ptp_on" };
extern const ShortRecordKey kGtmodeRec_price_sms_on __attribute__((aligned(8))) = { "price_sms_on" };
extern const LongRecordKey kGtmodeRec_price_sus_racing __attribute__((aligned(8))) = { "price_sus_racing" };
extern const LongRecordKey kGtmodeRec_price_sus_semi_racing __attribute__((aligned(8))) = { "price_sus_semi_racing" };
extern const LongRecordKey kGtmodeRec_price_sus_sports __attribute__((aligned(8))) = { "price_sus_sports" };
extern const ShortRecordKey kGtmodeRec_price_tbk_1 __attribute__((aligned(8))) = { "price_tbk_1" };
extern const ShortRecordKey kGtmodeRec_price_tbk_2 __attribute__((aligned(8))) = { "price_tbk_2" };
extern const ShortRecordKey kGtmodeRec_price_tbk_3 __attribute__((aligned(8))) = { "price_tbk_3" };
extern const ShortRecordKey kGtmodeRec_price_tbk_4 __attribute__((aligned(8))) = { "price_tbk_4" };
extern const ShortRecordKey kGtmodeRec_price_tcs_on __attribute__((aligned(8))) = { "price_tcs_on" };
extern const LongRecordKey kGtmodeRec_price_tir_control __attribute__((aligned(8))) = { "price_tir_control" };
extern const ShortRecordKey kGtmodeRec_price_tir_dirt __attribute__((aligned(8))) = { "price_tir_dirt" };
extern const ShortRecordKey kGtmodeRec_price_tir_hard __attribute__((aligned(8))) = { "price_tir_hard" };
extern const LongRecordKey kGtmodeRec_price_tir_medium __attribute__((aligned(8))) = { "price_tir_medium" };
extern const LongRecordKey kGtmodeRec_price_tir_medium_hard __attribute__((aligned(8))) = { "price_tir_medium_hard" };
extern const LongRecordKey kGtmodeRec_price_tir_medium_soft __attribute__((aligned(8))) = { "price_tir_medium_soft" };
extern const ShortRecordKey kGtmodeRec_price_tir_soft __attribute__((aligned(8))) = { "price_tir_soft" };
extern const LongRecordKey kGtmodeRec_price_tir_sports __attribute__((aligned(8))) = { "price_tir_sports" };
extern const LongRecordKey kGtmodeRec_price_tir_super_hard __attribute__((aligned(8))) = { "price_tir_super_hard" };
extern const LongRecordKey kGtmodeRec_price_tir_super_soft __attribute__((aligned(8))) = { "price_tir_super_soft" };
extern const ShortRecordKey kGtmodeRec_price_tms_close __attribute__((aligned(8))) = { "price_tms_close" };
extern const LongRecordKey kGtmodeRec_price_tms_super_close __attribute__((aligned(8))) = { "price_tms_super_close" };
extern const LongRecordKey kGtmodeRec_price_tms_variable __attribute__((aligned(8))) = { "price_tms_variable" };
extern const ShortRecordKey kGtmodeRec_price_vcd_on __attribute__((aligned(8))) = { "price_vcd_on" };
extern const ShortRecordKey kGtmodeRec_price_wheel __attribute__((aligned(8))) = { "price_wheel" };
extern const ShortRecordKey kGtmodeRec_price_wtr_1 __attribute__((aligned(8))) = { "price_wtr_1" };
extern const ShortRecordKey kGtmodeRec_price_wtr_2 __attribute__((aligned(8))) = { "price_wtr_2" };
extern const ShortRecordKey kGtmodeRec_price_wtr_3 __attribute__((aligned(8))) = { "price_wtr_3" };
extern const ShortRecordKey kGtmodeRec_race_item __attribute__((aligned(8))) = { "race_item" };
extern const ShortRecordKey kGtmodeRec_race_prize_1 __attribute__((aligned(8))) = { "race_prize_1" };
extern const ShortRecordKey kGtmodeRec_race_prize_2 __attribute__((aligned(8))) = { "race_prize_2" };
extern const ShortRecordKey kGtmodeRec_race_prize_3 __attribute__((aligned(8))) = { "race_prize_3" };
extern const ShortRecordKey kGtmodeRec_race_prize_4 __attribute__((aligned(8))) = { "race_prize_4" };
extern const ShortRecordKey kGtmodeRec_race_prize_5 __attribute__((aligned(8))) = { "race_prize_5" };
extern const ShortRecordKey kGtmodeRec_race_prize_6 __attribute__((aligned(8))) = { "race_prize_6" };
extern const LongRecordKey kGtmodeRec_regulation_aspiration __attribute__((aligned(8))) = { "regulation_aspiration" };
extern const ShortRecordKey kGtmodeRec_regulation_car __attribute__((aligned(8))) = { "regulation_car" };
extern const LongRecordKey kGtmodeRec_regulation_dr_type __attribute__((aligned(8))) = { "regulation_dr_type" };
extern const LongRecordKey kGtmodeRec_regulation_license __attribute__((aligned(8))) = { "regulation_license" };
extern const LongRecordKey kGtmodeRec_regulation_power __attribute__((aligned(8))) = { "regulation_power" };
extern const ShortRecordKey kGtmodeRec_regulation_tire __attribute__((aligned(8))) = { "regulation_tire" };
extern const LongRecordKey kGtmodeRec_regulation_tuning __attribute__((aligned(8))) = { "regulation_tuning" };
extern const ShortRecordKey kGtmodeRec_scroll_bar __attribute__((aligned(8))) = { "scroll_bar" };
extern const ShortRecordKey kGtmodeRec_slow_decay __attribute__((aligned(8))) = { "slow_decay" };
extern const ShortRecordKey kGtmodeRec_spec_aspiration __attribute__((aligned(8))) = { "spec_aspiration" };
extern const LongRecordKey kGtmodeRec_spec_displacement __attribute__((aligned(8))) = { "spec_displacement" };
extern const LongRecordKey kGtmodeRec_spec_displacement_real __attribute__((aligned(8))) = { "spec_displacement_real" };
extern const ShortRecordKey kGtmodeRec_spec_drive_type __attribute__((aligned(8))) = { "spec_drive_type" };
extern const LongRecordKey kGtmodeRec_spec_engine_type __attribute__((aligned(8))) = { "spec_engine_type" };
extern const ShortRecordKey kGtmodeRec_spec_height __attribute__((aligned(8))) = { "spec_height" };
extern const ShortRecordKey kGtmodeRec_spec_length __attribute__((aligned(8))) = { "spec_length" };
extern const ShortRecordKey kGtmodeRec_spec_max_power __attribute__((aligned(8))) = { "spec_max_power" };
extern const LongRecordKey kGtmodeRec_spec_max_power_real __attribute__((aligned(8))) = { "spec_max_power_real" };
extern const ShortRecordKey kGtmodeRec_spec_max_torque __attribute__((aligned(8))) = { "spec_max_torque" };
extern const LongRecordKey kGtmodeRec_spec_max_torque_real __attribute__((aligned(8))) = { "spec_max_torque_real" };
extern const ShortRecordKey kGtmodeRec_spec_p_w_ratio __attribute__((aligned(8))) = { "spec_p_w_ratio" };
extern const LongRecordKey kGtmodeRec_spec_p_w_ratio_real __attribute__((aligned(8))) = { "spec_p_w_ratio_real" };
extern const ShortRecordKey kGtmodeRec_spec_t_w_ratio __attribute__((aligned(8))) = { "spec_t_w_ratio" };
extern const LongRecordKey kGtmodeRec_spec_t_w_ratio_real __attribute__((aligned(8))) = { "spec_t_w_ratio_real" };
extern const ShortRecordKey kGtmodeRec_spec_tread_f __attribute__((aligned(8))) = { "spec_tread_f" };
extern const ShortRecordKey kGtmodeRec_spec_tread_r __attribute__((aligned(8))) = { "spec_tread_r" };
extern const ShortRecordKey kGtmodeRec_spec_weight __attribute__((aligned(8))) = { "spec_weight" };
extern const ShortRecordKey kGtmodeRec_spec_wheel_base __attribute__((aligned(8))) = { "spec_wheel_base" };
extern const ShortRecordKey kGtmodeRec_spec_width __attribute__((aligned(8))) = { "spec_width" };
extern const LongRecordKey kGtmodeRec_status_ave_prize_car __attribute__((aligned(8))) = { "status_ave_prize_car" };
extern const ShortRecordKey kGtmodeRec_status_avg_win __attribute__((aligned(8))) = { "status_avg_win" };
extern const ShortRecordKey kGtmodeRec_status_complete __attribute__((aligned(8))) = { "status_complete" };
extern const ShortRecordKey kGtmodeRec_status_no_cars __attribute__((aligned(8))) = { "status_no_cars" };
extern const ShortRecordKey kGtmodeRec_status_no_lc_b __attribute__((aligned(8))) = { "status_no_lc_b" };
extern const ShortRecordKey kGtmodeRec_status_no_lc_g __attribute__((aligned(8))) = { "status_no_lc_g" };
extern const ShortRecordKey kGtmodeRec_status_no_lc_s __attribute__((aligned(8))) = { "status_no_lc_s" };
extern const LongRecordKey kGtmodeRec_status_no_trophy __attribute__((aligned(8))) = { "status_no_trophy" };
extern const LongRecordKey kGtmodeRec_status_prize_money __attribute__((aligned(8))) = { "status_prize_money" };
extern const LongRecordKey kGtmodeRec_status_ttl_car_price __attribute__((aligned(8))) = { "status_ttl_car_price" };
extern const LongRecordKey kGtmodeRec_status_ttl_milage __attribute__((aligned(8))) = { "status_ttl_milage" };
extern const LongRecordKey kGtmodeRec_status_ttl_races __attribute__((aligned(8))) = { "status_ttl_races" };
extern const ShortRecordKey kGtmodeRec_status_ttl_wins __attribute__((aligned(8))) = { "status_ttl_wins" };
extern const ShortRecordKey kGtmodeRec_tuner_logo __attribute__((aligned(8))) = { "tuner_logo" };
extern const ShortRecordKey kGtmodeRec_user_carname __attribute__((aligned(8))) = { "user_carname" };
extern const LongRecordKey kGtmodeRec_user_carname_full __attribute__((aligned(8))) = { "user_carname_full" };
extern const ShortRecordKey kGtmodeRec_user_day __attribute__((aligned(8))) = { "user_day" };
extern const ShortRecordKey kGtmodeRec_user_day_unit __attribute__((aligned(8))) = { "user_day_unit" };
extern const ShortRecordKey kGtmodeRec_user_license __attribute__((aligned(8))) = { "user_license" };
extern const ShortRecordKey kGtmodeRec_user_money __attribute__((aligned(8))) = { "user_money" };
extern const LongRecordKey kGtmodeRec_violated_license __attribute__((aligned(8))) = { "violated_license" };

namespace gt2k_menu {

extern WidgetRecord gtmodePageRecords[];

WidgetRecord gtmodePageRecords[221] = {
    WidgetRecord(kGtmodeRec_arrow_dec.s, createArrow, 1),
    WidgetRecord(kGtmodeRec_arrow_inc.s, createArrow),
    WidgetRecord("blink", createScriptedItem),
    WidgetRecord(kGtmodeRec_car_buy_price.s, createCallbackText, formatCarBuyPrice),
    WidgetRecord(kGtmodeRec_car_color_box.s, createColorBox, carColorList, selectCarColor),
    WidgetRecord(kGtmodeRec_car_color_name.s, createCallbackText, formatCarColorName),
    WidgetRecord(kGtmodeRec_car_current_torque.s, createCallbackText, cb_formatCurrentCarPower),
    WidgetRecord(kGtmodeRec_car_drive_type.s, createCallbackText, cb_formatFocusedCarDriveType),
    WidgetRecord(kGtmodeRec_car_kilometrage.s, createCallbackText, cb_formatFocusedCarMileage),
    WidgetRecord(kGtmodeRec_car_logo.s, createSelectedCarItem),
    WidgetRecord(kGtmodeRec_car_max_power.s, createCallbackText, cb_formatShowRoomPeakPower),
    WidgetRecord(kGtmodeRec_car_max_torque.s, createCallbackText, cb_formatShowRoomPeakTorque),
    WidgetRecord(kGtmodeRec_car_previous_torque.s, createCallbackText, cb_formatPreviousCarPower),
    WidgetRecord(kGtmodeRec_car_render_buy.s, cb_spawnFocusedCarInBuyColor, 11),
    WidgetRecord(kGtmodeRec_car_render_car_wash.s, cb_spawnCurrentCarModel, 8),
    WidgetRecord(kGtmodeRec_car_render_from.s, cb_spawnFocusedCar, 4),
    WidgetRecord(kGtmodeRec_car_render_garage.s, cb_spawnFocusedCar, 5),
    WidgetRecord(kGtmodeRec_car_render_mine.s, cb_spawnCurrentCarModel, 5),
    WidgetRecord(kGtmodeRec_car_render_mine_side.s, cb_spawnCurrentCarModel, 5),
    WidgetRecord(kGtmodeRec_car_render_oil_change.s, cb_spawnCurrentCarModel, 10),
    WidgetRecord(kGtmodeRec_car_render_shop.s, cb_spawnFocusedCar, 4),
    WidgetRecord(kGtmodeRec_car_render_wheel.s, cb_spawnWheelPageCar, 6),
    WidgetRecord(kGtmodeRec_car_render_wheel_shop.s, cb_spawnCurrentCarModel, 7),
    WidgetRecord(kGtmodeRec_car_sell_price.s, createCallbackText, formatCarSellPrice),
    WidgetRecord(kGtmodeRec_car_weight.s, createCallbackText, formatCarWeight),
    WidgetRecord(kGtmodeRec_color_name_box.s, createCallbackText, formatColorNameBox),
    WidgetRecord(kGtmodeRec_disp_license_cup_a1.s, createLicenseCup, 16),
    WidgetRecord(kGtmodeRec_disp_license_cup_a2.s, createLicenseCup, 17),
    WidgetRecord(kGtmodeRec_disp_license_cup_a3.s, createLicenseCup, 18),
    WidgetRecord(kGtmodeRec_disp_license_cup_a4.s, createLicenseCup, 19),
    WidgetRecord(kGtmodeRec_disp_license_cup_a5.s, createLicenseCup, 20),
    WidgetRecord(kGtmodeRec_disp_license_cup_a6.s, createLicenseCup, 21),
    WidgetRecord(kGtmodeRec_disp_license_cup_a7.s, createLicenseCup, 22),
    WidgetRecord(kGtmodeRec_disp_license_cup_a8.s, createLicenseCup, 23),
    WidgetRecord(kGtmodeRec_disp_license_cup_b1.s, createLicenseCup),
    WidgetRecord(kGtmodeRec_disp_license_cup_b2.s, createLicenseCup, 1),
    WidgetRecord(kGtmodeRec_disp_license_cup_b3.s, createLicenseCup, 2),
    WidgetRecord(kGtmodeRec_disp_license_cup_b4.s, createLicenseCup, 3),
    WidgetRecord(kGtmodeRec_disp_license_cup_b5.s, createLicenseCup, 4),
    WidgetRecord(kGtmodeRec_disp_license_cup_b6.s, createLicenseCup, 5),
    WidgetRecord(kGtmodeRec_disp_license_cup_b7.s, createLicenseCup, 6),
    WidgetRecord(kGtmodeRec_disp_license_cup_b8.s, createLicenseCup, 7),
    WidgetRecord(kGtmodeRec_disp_license_cup_ia1.s, createLicenseCup, 48),
    WidgetRecord(kGtmodeRec_disp_license_cup_ia2.s, createLicenseCup, 49),
    WidgetRecord(kGtmodeRec_disp_license_cup_ia3.s, createLicenseCup, 50),
    WidgetRecord(kGtmodeRec_disp_license_cup_ia4.s, createLicenseCup, 51),
    WidgetRecord(kGtmodeRec_disp_license_cup_ia5.s, createLicenseCup, 52),
    WidgetRecord(kGtmodeRec_disp_license_cup_ia6.s, createLicenseCup, 53),
    WidgetRecord(kGtmodeRec_disp_license_cup_ia7.s, createLicenseCup, 54),
    WidgetRecord(kGtmodeRec_disp_license_cup_ia8.s, createLicenseCup, 55),
    WidgetRecord(kGtmodeRec_disp_license_cup_ib1.s, createLicenseCup, 32),
    WidgetRecord(kGtmodeRec_disp_license_cup_ib2.s, createLicenseCup, 33),
    WidgetRecord(kGtmodeRec_disp_license_cup_ib3.s, createLicenseCup, 34),
    WidgetRecord(kGtmodeRec_disp_license_cup_ib4.s, createLicenseCup, 35),
    WidgetRecord(kGtmodeRec_disp_license_cup_ib5.s, createLicenseCup, 36),
    WidgetRecord(kGtmodeRec_disp_license_cup_ib6.s, createLicenseCup, 37),
    WidgetRecord(kGtmodeRec_disp_license_cup_ib7.s, createLicenseCup, 38),
    WidgetRecord(kGtmodeRec_disp_license_cup_ib8.s, createLicenseCup, 39),
    WidgetRecord(kGtmodeRec_disp_license_cup_r1.s, createLicenseCup, 80),
    WidgetRecord(kGtmodeRec_disp_license_cup_r2.s, createLicenseCup, 81),
    WidgetRecord(kGtmodeRec_disp_license_cup_r3.s, createLicenseCup, 82),
    WidgetRecord(kGtmodeRec_disp_license_cup_r4.s, createLicenseCup, 83),
    WidgetRecord(kGtmodeRec_disp_license_cup_r5.s, createLicenseCup, 84),
    WidgetRecord(kGtmodeRec_disp_license_cup_r6.s, createLicenseCup, 85),
    WidgetRecord(kGtmodeRec_disp_license_cup_r7.s, createLicenseCup, 86),
    WidgetRecord(kGtmodeRec_disp_license_cup_r8.s, createLicenseCup, 87),
    WidgetRecord(kGtmodeRec_disp_license_cup_s1.s, createLicenseCup, 64),
    WidgetRecord(kGtmodeRec_disp_license_cup_s2.s, createLicenseCup, 65),
    WidgetRecord(kGtmodeRec_disp_license_cup_s3.s, createLicenseCup, 66),
    WidgetRecord(kGtmodeRec_disp_license_cup_s4.s, createLicenseCup, 67),
    WidgetRecord(kGtmodeRec_disp_license_cup_s5.s, createLicenseCup, 68),
    WidgetRecord(kGtmodeRec_disp_license_cup_s6.s, createLicenseCup, 69),
    WidgetRecord(kGtmodeRec_disp_license_cup_s7.s, createLicenseCup, 70),
    WidgetRecord(kGtmodeRec_disp_license_cup_s8.s, createLicenseCup, 71),
    WidgetRecord(kGtmodeRec_disp_ps_after.s, createCallbackText, formatInstalledPower, 1),
    WidgetRecord(kGtmodeRec_disp_ps_befor.s, createCallbackText, cb_formatCurrentCarPower),
    WidgetRecord(kGtmodeRec_disp_time_bronze.s, createLicenseTimeBronze),
    WidgetRecord(kGtmodeRec_disp_time_gold.s, createLicenseTimeGold),
    WidgetRecord(kGtmodeRec_disp_time_silver.s, createLicenseTimeSilver),
    WidgetRecord(kGtmodeRec_event_course_doc.s, createEventDescription),
    WidgetRecord(kGtmodeRec_event_course_logo.s, createEventTitle),
    WidgetRecord(kGtmodeRec_event_flyer.s, createCoursePlate),
    WidgetRecord(kGtmodeRec_event_hide.s, createCourseAvailability),
    WidgetRecord(kGtmodeRec_event_status.s, createEventStatus),
    WidgetRecord(kGtmodeRec_event_status_button01.s, createButtonMark, 1),
    WidgetRecord(kGtmodeRec_event_status_button02.s, createButtonMark, 2),
    WidgetRecord(kGtmodeRec_event_status_button03.s, createButtonMark, 3),
    WidgetRecord(kGtmodeRec_event_status_button04.s, createButtonMark, 4),
    WidgetRecord(kGtmodeRec_event_status_button05.s, createButtonMark, 5),
    WidgetRecord(kGtmodeRec_event_status_button06.s, createButtonMark, 6),
    WidgetRecord(kGtmodeRec_event_status_button07.s, createButtonMark, 7),
    WidgetRecord(kGtmodeRec_event_status_button08.s, createButtonMark, 8),
    WidgetRecord(kGtmodeRec_event_status_button09.s, createButtonMark, 9),
    WidgetRecord(kGtmodeRec_event_status_button10.s, createButtonMark, 10),
    WidgetRecord(kGtmodeRec_event_status_button11.s, createButtonMark, 11),
    WidgetRecord(kGtmodeRec_event_text.s, createCourseText),
    WidgetRecord(kGtmodeRec_focused_carname.s, createCallbackText, formatFocusedCarName),
    WidgetRecord(kGtmodeRec_focused_partsname.s, createCallbackText, formatFocusedPartsName),
    WidgetRecord(kGtmodeRec_focused_wheel_name.s, createCallbackText, formatFocusedWheelName),
    WidgetRecord(kGtmodeRec_goods_car_price.s, createCatalogPriceLabel),
    WidgetRecord(kGtmodeRec_ignore_control.s, ignoreControlPageEvent),
    WidgetRecord(kGtmodeRec_is_ride_car.s, createBoolItem, &GarageCarInfoFormatter::hasCurrentGarageCar, 1),
    WidgetRecord(kGtmodeRec_license_car_name.s, createLicenseCarLabel),
    WidgetRecord(kGtmodeRec_license_launch_speed.s, createLicenseSpeedLabel),
    WidgetRecord(kGtmodeRec_license_mark.s, createLicenseMark),
    WidgetRecord(kGtmodeRec_license_mark_rally.s, createSuperLicenseMark),
    WidgetRecord("mpeg", createMpegImage),
    WidgetRecord(kGtmodeRec_need_license.s, createEventLicenseMark),
    WidgetRecord(kGtmodeRec_oil_change_cylinder.s, createCylinder),
    WidgetRecord(kGtmodeRec_price_ayc_on.s, createCallbackText, formatPriceAycOn),
    WidgetRecord(kGtmodeRec_price_bbl_on.s, createCallbackText, formatPriceBblOn),
    WidgetRecord(kGtmodeRec_price_bkt_racing.s, createCallbackText, formatPriceBktRacing),
    WidgetRecord(kGtmodeRec_price_car_wash.s, createCallbackText, formatCarWashPrice),
    WidgetRecord(kGtmodeRec_price_clt_high.s, createCallbackText, formatPriceCltHigh),
    WidgetRecord(kGtmodeRec_price_clt_triple.s, createCallbackText, formatPriceCltTriple),
    WidgetRecord(kGtmodeRec_price_clt_twin.s, createCallbackText, formatPriceCltTwin),
    WidgetRecord(kGtmodeRec_price_cpu_on.s, createCallbackText, formatPriceCpuOn),
    WidgetRecord(kGtmodeRec_price_dsp_on.s, createCallbackText, formatPriceDspOn),
    WidgetRecord(kGtmodeRec_price_egb_on.s, createCallbackText, formatPriceEgbOn),
    WidgetRecord(kGtmodeRec_price_fly_cr_mo.s, createCallbackText, formatPriceFlyCrMo),
    WidgetRecord(kGtmodeRec_price_fly_light.s, createCallbackText, formatPriceFlyLight),
    WidgetRecord(kGtmodeRec_price_fly_light_cr_mo.s, createCallbackText, formatPriceFlyLightCrMo),
    WidgetRecord(kGtmodeRec_price_icl_racing_big.s, createCallbackText, formatPriceIclRacingBig),
    WidgetRecord(kGtmodeRec_price_icl_sports.s, createCallbackText, formatPriceIclSports),
    WidgetRecord(kGtmodeRec_price_lsd_1.s, createCallbackText, formatPriceLsd1),
    WidgetRecord(kGtmodeRec_price_lsd_15.s, createCallbackText, formatPriceLsd15),
    WidgetRecord(kGtmodeRec_price_lsd_2.s, createCallbackText, formatPriceLsd2),
    WidgetRecord(kGtmodeRec_price_lsd_variable.s, createCallbackText, formatPriceLsdVariable),
    WidgetRecord(kGtmodeRec_price_muf_racing.s, createCallbackText, formatPriceMufRacing),
    WidgetRecord(kGtmodeRec_price_muf_semi_racing.s, createCallbackText, formatPriceMufSemiRacing),
    WidgetRecord(kGtmodeRec_price_muf_sports.s, createCallbackText, formatPriceMufSports),
    WidgetRecord(kGtmodeRec_price_nat_1.s, createCallbackText, formatPriceNat1),
    WidgetRecord(kGtmodeRec_price_nat_2.s, createCallbackText, formatPriceNat2),
    WidgetRecord(kGtmodeRec_price_nat_3.s, createCallbackText, formatPriceNat3),
    WidgetRecord(kGtmodeRec_price_oil_change.s, createCallbackText, formatOilChangePrice),
    WidgetRecord(kGtmodeRec_price_prp_on.s, createCallbackText, formatPricePrpOn),
    WidgetRecord(kGtmodeRec_price_ptp_on.s, createCallbackText, formatPricePtpOn),
    WidgetRecord(kGtmodeRec_price_sms_on.s, createCallbackText, formatPriceSmsOn),
    WidgetRecord(kGtmodeRec_price_sus_racing.s, createCallbackText, formatPriceSusRacing),
    WidgetRecord(kGtmodeRec_price_sus_semi_racing.s, createCallbackText, formatPriceSusSemiRacing),
    WidgetRecord(kGtmodeRec_price_sus_sports.s, createCallbackText, formatPriceSusSports),
    WidgetRecord(kGtmodeRec_price_tbk_1.s, createCallbackText, formatPriceTbk1),
    WidgetRecord(kGtmodeRec_price_tbk_2.s, createCallbackText, formatPriceTbk2),
    WidgetRecord(kGtmodeRec_price_tbk_3.s, createCallbackText, formatPriceTbk3),
    WidgetRecord(kGtmodeRec_price_tbk_4.s, createCallbackText, formatPriceTbk4),
    WidgetRecord(kGtmodeRec_price_tcs_on.s, createCallbackText, formatPriceTcsOn),
    WidgetRecord(kGtmodeRec_price_tir_control.s, createCallbackText, formatPriceTirControl),
    WidgetRecord(kGtmodeRec_price_tir_dirt.s, createCallbackText, formatPriceTirDirt),
    WidgetRecord(kGtmodeRec_price_tir_hard.s, createCallbackText, formatPriceTirHard),
    WidgetRecord(kGtmodeRec_price_tir_medium.s, createCallbackText, formatPriceTirMedium),
    WidgetRecord(kGtmodeRec_price_tir_medium_hard.s, createCallbackText, formatPriceTirMediumHard),
    WidgetRecord(kGtmodeRec_price_tir_medium_soft.s, createCallbackText, formatPriceTirMediumSoft),
    WidgetRecord(kGtmodeRec_price_tir_soft.s, createCallbackText, formatPriceTirSoft),
    WidgetRecord(kGtmodeRec_price_tir_sports.s, createCallbackText, formatPriceTirSports),
    WidgetRecord(kGtmodeRec_price_tir_super_hard.s, createCallbackText, formatPriceTirSuperHard),
    WidgetRecord(kGtmodeRec_price_tir_super_soft.s, createCallbackText, formatPriceTirSuperSoft),
    WidgetRecord(kGtmodeRec_price_tms_close.s, createCallbackText, formatPriceTmsClose),
    WidgetRecord(kGtmodeRec_price_tms_super_close.s, createCallbackText, formatPriceTmsSuperClose),
    WidgetRecord(kGtmodeRec_price_tms_variable.s, createCallbackText, formatPriceTmsVariable),
    WidgetRecord(kGtmodeRec_price_vcd_on.s, createCallbackText, formatPriceVcdOn),
    WidgetRecord(kGtmodeRec_price_wheel.s, createCallbackText, formatWheelPrice),
    WidgetRecord(kGtmodeRec_price_wtr_1.s, createCallbackText, formatPriceWtr1),
    WidgetRecord(kGtmodeRec_price_wtr_2.s, createCallbackText, formatPriceWtr2),
    WidgetRecord(kGtmodeRec_price_wtr_3.s, createCallbackText, formatPriceWtr3),
    WidgetRecord(kGtmodeRec_race_item.s, createRaceIcon),
    WidgetRecord(kGtmodeRec_race_prize_1.s, createCallbackText, formatPrize1st),
    WidgetRecord(kGtmodeRec_race_prize_2.s, createCallbackText, formatPrize2nd),
    WidgetRecord(kGtmodeRec_race_prize_3.s, createCallbackText, formatPrize3rd),
    WidgetRecord(kGtmodeRec_race_prize_4.s, createCallbackText, formatPrize4th),
    WidgetRecord(kGtmodeRec_race_prize_5.s, createCallbackText, formatPrize5th),
    WidgetRecord(kGtmodeRec_race_prize_6.s, createCallbackText, formatPrize6th),
    WidgetRecord(kGtmodeRec_regulation_aspiration.s, createAspirationCondition),
    WidgetRecord(kGtmodeRec_regulation_car.s, createCarCondition),
    WidgetRecord(kGtmodeRec_regulation_dr_type.s, createDrivetrainCondition),
    WidgetRecord(kGtmodeRec_regulation_license.s, createLicenseCondition),
    WidgetRecord(kGtmodeRec_regulation_power.s, createPowerCondition),
    WidgetRecord(kGtmodeRec_regulation_tire.s, createTireCondition),
    WidgetRecord(kGtmodeRec_regulation_tuning.s, createTuningCondition),
    WidgetRecord(kGtmodeRec_scroll_bar.s, createScrollBar, currentPageList),
    WidgetRecord(kGtmodeRec_slow_decay.s, createSubItem),
    WidgetRecord(kGtmodeRec_spec_aspiration.s, createCallbackText, formatSpecAspiration),
    WidgetRecord(kGtmodeRec_spec_displacement.s, createCallbackText, cb_formatSpecDisplacement),
    WidgetRecord(kGtmodeRec_spec_displacement_real.s, createCallbackText, cb_formatSpecDisplacement),
    WidgetRecord(kGtmodeRec_spec_drive_type.s, createCallbackText, formatSpecDriveType),
    WidgetRecord(kGtmodeRec_spec_engine_type.s, createCallbackText, formatSpecEngineType),
    WidgetRecord(kGtmodeRec_spec_height.s, createCallbackText, cb_formatSpecHeight),
    WidgetRecord(kGtmodeRec_spec_length.s, createCallbackText, cb_formatSpecLength),
    WidgetRecord(kGtmodeRec_spec_max_power.s, createCallbackText, formatSpecMaxPower),
    WidgetRecord(kGtmodeRec_spec_max_power_real.s, createCallbackText, formatSpecMaxPowerReal),
    WidgetRecord(kGtmodeRec_spec_max_torque.s, createCallbackText, formatSpecMaxTorque),
    WidgetRecord(kGtmodeRec_spec_max_torque_real.s, createCallbackText, formatSpecMaxTorqueReal),
    WidgetRecord(kGtmodeRec_spec_p_w_ratio.s, createCallbackText, formatPowerWeightRatio),
    WidgetRecord(kGtmodeRec_spec_p_w_ratio_real.s, createCallbackText, formatPowerWeightRatioReal),
    WidgetRecord(kGtmodeRec_spec_t_w_ratio.s, createCallbackText, formatTorqueWeightRatio),
    WidgetRecord(kGtmodeRec_spec_t_w_ratio_real.s, createCallbackText, formatTorqueWeightRatioReal),
    WidgetRecord(kGtmodeRec_spec_tread_f.s, createCallbackText, formatTreadFront),
    WidgetRecord(kGtmodeRec_spec_tread_r.s, createCallbackText, formatTreadRear),
    WidgetRecord(kGtmodeRec_spec_weight.s, createCallbackText, formatWeight),
    WidgetRecord(kGtmodeRec_spec_wheel_base.s, createCallbackText, cb_formatSpecWheelBase),
    WidgetRecord(kGtmodeRec_spec_width.s, createCallbackText, cb_formatSpecWidth),
    WidgetRecord(kGtmodeRec_status_ave_prize_car.s, createCallbackText, formatAveragePrizeCar),
    WidgetRecord(kGtmodeRec_status_avg_win.s, createCallbackText, formatAverageWin),
    WidgetRecord(kGtmodeRec_status_complete.s, createCallbackText, formatCompletion),
    WidgetRecord(kGtmodeRec_status_no_cars.s, createCallbackText, cb_formatCarCount),
    WidgetRecord(kGtmodeRec_status_no_lc_b.s, createCallbackText, formatBronzeLicenses),
    WidgetRecord(kGtmodeRec_status_no_lc_g.s, createCallbackText, formatGoldLicenses),
    WidgetRecord(kGtmodeRec_status_no_lc_s.s, createCallbackText, formatSilverLicenses),
    WidgetRecord(kGtmodeRec_status_no_trophy.s, createCallbackText, formatTrophyCount),
    WidgetRecord(kGtmodeRec_status_prize_money.s, createCallbackText, formatPrizeMoney),
    WidgetRecord(kGtmodeRec_status_ttl_car_price.s, createCallbackText, formatTotalCarPrice),
    WidgetRecord(kGtmodeRec_status_ttl_milage.s, createCallbackText, cb_formatTotalDistance),
    WidgetRecord(kGtmodeRec_status_ttl_races.s, createCallbackText, formatTotalRaces),
    WidgetRecord(kGtmodeRec_status_ttl_wins.s, createCallbackText, formatTotalWins),
    WidgetRecord(kGtmodeRec_tuner_logo.s, createCarNameItem),
    WidgetRecord(kGtmodeRec_user_carname.s, createCallbackText, cb_formatCurrentCarModel),
    WidgetRecord(kGtmodeRec_user_carname_full.s, createCallbackText, cb_formatCurrentCarModelAndLabel),
    WidgetRecord(kGtmodeRec_user_day.s, createCallbackText, formatUserDay, 1),
    // The Japanese page builds the day unit as a day counter label.
#if !GT3_LOCALIZED_TEXT
    WidgetRecord(kGtmodeRec_user_day_unit.s, createDayLabel),
#else
    WidgetRecord(kGtmodeRec_user_day_unit.s, createFormattedStatusItem),
#endif
    WidgetRecord(kGtmodeRec_user_license.s, createLicenseName),
    WidgetRecord(kGtmodeRec_user_money.s, createCallbackText, formatUserMoney),
    WidgetRecord(kGtmodeRec_violated_license.s, createLicenseNeeded),
};

extern const int gtmodePageRecordCount = 221;

} // namespace gt2k_menu
