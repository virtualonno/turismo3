#include "core/camera/menu_car_camera.h"
#include <new>
#include "core/garage/car_information_flags.h"
#include "core/garage/garage_entries.h"
#include "core/garage/record_data.h"
#include "core/garage/status_slots.h"
#include "core/garage/tuning_garage.h"
#include "core/menu/game_status_owner.h"
#include "core/menu/garage_wheel_model.h"
#include "core/menu/operator_base.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#include "core/menu/smart_index_double_range.h"
#include "core/menu/operator_list.h"
#include "core/menu/button_list_types.h"
#include "core/menu/records_menu_arg_type.h"
#include "core/garage/reguration_result.h"
#include "core/system/unit_arena_64.h"
#include "core/menu/tumble_car_type.h"
#include "core/menu/gtmode_control.h"
#include "core/menu/object.h"
#include "core/menu/page_manager.h"
#include "core/garage/game_status_view.h"
#include "core/menu/car_preview_color_manager.h"
#include "core/menu/result_text.h"
#include "core/system/audio_rpc.h"
#include "core/system/video_mode.h"
#include <string.h>

extern "C" {
unsigned long carDatabaseKey(const char *name);
void resetReplayOwner(void *owner, int flag);
}

static inline StatusSlots *sessionSlots(GarageSession *session) {
    return reinterpret_cast<StatusSlots *>(session);
}

void setSessionCarCode(GarageSession *session, const char *name);
void rideGarageCar(TuningGarage *garage, unsigned int carId);
void buyGuestGarageCar(TuningGarage *garage, void *spec);
void sellGarageCar(TuningGarage *garage, unsigned int carId);
void buyGarageWheel(TuningGarage *garageArg, const char *code);
unsigned int lookupPartIdByName(const char *partCode);
int lookupServicePrice(CourseDatabase *db, const char *name);
extern void setActiveStatusSlot(unsigned int param_0, unsigned int param_1);
extern unsigned int savedGarageCarAt(unsigned int status, int id);
extern void setStatusSlotsSecondaryName(unsigned int param_0, const char *text);
extern GarageCarRecord *savedGarageSelectedCar(unsigned int status);
extern unsigned int garageCarCellName(unsigned int car);
extern void buyGarageCarColor(void *status, unsigned int carKey, int colorIndex);
extern WheelEntry *savedGarageWheelAt(unsigned int status, int id);
extern unsigned long wheelEntryKey(const WheelEntry *wheel);
extern void scheduleTumbleAction(void *parent, int arg, int frames);
extern void carEntryPower(GarageCarEntry *entry, int *power, int *rpm);
extern void installCarPart(void *equipment, int part);
extern void playMenuSe(int soundId);

static const int TUMBLE_DELAY_FRAMES = VideoFrameRate / 2;
static const int IDLE_DELAY_FRAMES = 3 * VideoFrameRate;

struct TumbleCarData {
    unsigned char pad00[0xf8];
    unsigned long long wheelKey;
};

namespace gt2k_menu {

struct OilChangeCylinderFlags {
    void activate();
};

struct TumbleCarListItem : public Transitive {
    virtual void onListSlot9();
    virtual void onListSlot10();
    virtual int getId();
};

struct WheelSelectSession {
    unsigned char pad000[0x53c];
    GarageWheelModel *model;
    unsigned char pad540[0x548 - 0x540];
    char selectedWheel[1];
};

static inline WheelSelectSession *wheelSelectSession(void *status) {
    return reinterpret_cast<WheelSelectSession *>(
        reinterpret_cast<unsigned char *>(status) + 0x307c8);
}

static inline void setWheelKey(unsigned char *status, long long key) {
    *reinterpret_cast<long long *>(status + 0xf8) = key;
}

struct CarWashInstallControl {
    unsigned char pad000[0xe50];
    int power;
};

struct CarWashModel {
    unsigned char pad000[0x174];
    float angle;
};

struct CarWashOwner {
    unsigned char pad000[0xae0];
    Object *parent;
};

struct CarWashControl {
    unsigned char pad000[740];
    CarWashOwner owner;
};

inline void TumbleCar::onUpdate() {
    switch (m_state) {
    case 0:
        m_timer--;
        if (m_timer < 0) {
            m_state = 1;
            m_timer = IDLE_DELAY_FRAMES;
            playMenuSe(2);
        }
        break;
    case 1:
        *m_angle += 10000.0f;
        m_timer--;
        if (m_timer < 0) {
            if (m_model != 0) {
                m_model->flag = 0;
            }
            resetReplayOwner(m_owner, 0);
            markDead();
        }
        break;
    }
}

/* The commands of the GT mode pages that change the garage or leave for another mode. */
struct TumbleCarActions {
    GtmodeControl control;

    void setCarCode(const char *code);
    void setRaceCode(const char *code);
    void setRaceCodeChamp(const char *code);
    void setRaceCodeSpot(const char *code);
    void setRaceCodeInfo(const char *code) __asm__("setRaceCodeInfo__Q29gt2k_menu16TumbleCarActions");
    static void clearRaceCode();
    static void clearFocusCar();
    static void buyGuestCar();
    static void rideCar();
    static void sellCar();
    void setFocusWheelCode(const char *code) __asm__("setFocusWheelCode__Q29gt2k_menu16TumbleCarActions");
    static void buyWheel();
    static void goArcadeMenu();
    static void goRace();
    static void goPreview();
    void goLicense(const char *code);
    void goMachineTest(const char *code);
    static void goReplayTheater();
    static void goDemonstration();
    static void goLogger();
    static void goLoadGameMenu();
    static void goSaveGameMenu();
    static void goFileOperation();
    static void goOption();
    static void goSetting();
    static void goTrade();
    static void goSaveInHome();
    void setFocusParts(const char *code);
    void oilChange();
};

struct TumbleCarHelpers {
    unsigned char pad00[0x290];
    unsigned char notifier[0xdc8 - 0x290];
    int selectedIndex;
    unsigned char padcc[0xdd4 - 0xdcc];
    TumbleCarListItem *items[0x1e];
    int pad_e4c;
    int fittedPartId;

    void selectGarageCar();
    void discardGarageCar();
    void buyCurrentCarColor();
    void selectWheelItem();
    void equipSelectedWheel();
    void startEventAndCount(const char *eventId);
    static void buyAllOwnedSetParts();
    void buyAndEquipFocusedPart();
};

/* The commands that leave a GT mode page for another part of the menu. */
struct TumbleCarFlags {
    GtmodeControl control;
    void goSitemap();
    void goTop();
    void setFocusReplayTheater();
};

/* The commands that sort the garage list. */
struct TumbleCarModes {
    GtmodeControl control;
    void setSortColor();
    void setSortDate();
    void setSortDistance();
    void setSortMaker();
    void setSortName();
    void setSortPower();
    void setSortPrice();
    void setSortDrive();
    void setSortAspiration();
};

void TumbleCarActions::setCarCode(const char *code) {
    setSessionCarCode(getSession(), code);
    selectCarPreviewCode(getCarPreviewManager(), code);
}

void TumbleCarActions::setRaceCode(const char *code) {
    sessionSlots(getSession())->setName(code);
    getSession()->raceMode = 4;
}

void TumbleCarActions::setRaceCodeChamp(const char *code) {
    char buf[64];
    strcpy(buf, code);
    int len = strlen(buf);
    buf[len - 1] += 1;
    sessionSlots(getSession())->setName(buf);
    getSession()->raceMode = 2;
}

void TumbleCarActions::setRaceCodeSpot(const char *code) {
    sessionSlots(getSession())->setName(code);
    getSession()->raceMode = 3;
}

void TumbleCarActions::setRaceCodeInfo(const char *code) {
    char name[64];
    readMenuArgString(name, code);
    sessionSlots(getSession())->setName(name);
}

void TumbleCarActions::clearRaceCode() {
    sessionSlots(getSession())->setName("");
}

void TumbleCarActions::clearFocusCar() {
    sessionSlots(getSession())->resetActive();
}

void TumbleCarHelpers::selectGarageCar() {
    int id = items[selectedIndex]->getId();
    unsigned int car = savedGarageCarAt(reinterpret_cast<unsigned int>(gt2k_game::getGameStatus()), id);
    setActiveStatusSlot(reinterpret_cast<unsigned int>(getSession()), car);
    getSession()->focusedGarageCar = id;
}

void TumbleCarHelpers::discardGarageCar() {
    int id = items[selectedIndex]->getId();
    unsigned int car = savedGarageCarAt(reinterpret_cast<unsigned int>(gt2k_game::getGameStatusOwner()->get()), id);
    setActiveStatusSlot(reinterpret_cast<unsigned int>(getSession()), car);
}

void TumbleCarHelpers::buyCurrentCarColor() {
    unsigned int car = reinterpret_cast<unsigned int>(getSession()->currentCar);
    int color = getSession()->buyColor;
    void *status = gt2k_game::getGameStatus();
    buyGarageCarColor(status, garageCarCellName(car), color);
    getSession()->focusedGarageCar = 0;
    scheduleTumbleAction(notifier, 0, TUMBLE_DELAY_FRAMES);
}

void TumbleCarActions::buyGuestCar() {
    void *carSpec = getSession()->currentCar;
    buyGuestGarageCar(getGarage(), carSpec);
    getSession()->focusedGarageCar = 0;
}

void TumbleCarActions::rideCar() {
    unsigned int carId = (unsigned int)getSession()->focusedGarageCar;
    rideGarageCar(getGarage(), carId);
}

void TumbleCarActions::sellCar() {
    unsigned int carId = (unsigned int)getSession()->focusedGarageCar;
    sellGarageCar(getGarage(), carId);
}

void TumbleCarHelpers::selectWheelItem() {
    int id = items[selectedIndex]->getId();
    getSession()->focusedWheel = id;
}

void TumbleCarHelpers::equipSelectedWheel() {
    TumbleCarData *car = reinterpret_cast<TumbleCarData *>(getSession()->currentCar);
    int id = getSession()->focusedWheel;
    WheelEntry *entry = savedGarageWheelAt(reinterpret_cast<unsigned int>(gt2k_game::getGameStatus()), id);
    if (entry->data.name[0] == 0) {
        car->wheelKey = 0;
    } else {
        car->wheelKey = wheelEntryKey(entry);
    }
    scheduleTumbleAction(notifier, 12, TUMBLE_DELAY_FRAMES);
}

void TumbleCarActions::setFocusWheelCode(const char *code) {
    char name[64];
    readMenuArgString(name, code);
    strcpy(getSession()->focusedWheelCode, name);
}

void TumbleCarActions::buyWheel() {
    const char *code = getSession()->focusedWheelCode;
    buyGarageWheel(getGarage(), code);
}

void selectGarageWheel(unsigned char *control) {
    unsigned char *status = reinterpret_cast<unsigned char *>(
        savedGarageSelectedCar(reinterpret_cast<unsigned int>(gt2k_game::getGameStatus())));
    char *wheelName = wheelSelectSession(gt2k_game::getGameStatus())->selectedWheel;
    setWheelKey(status, carDatabaseKey(wheelName));
    scheduleTumbleAction(&reinterpret_cast<GtmodeControl *>(control)->m_render.m_root, 12, TUMBLE_DELAY_FRAMES);
    wheelSelectSession(gt2k_game::getGameStatus())->model->setWheelName(wheelName);
}

void TumbleCarActions::goArcadeMenu() {
    getSession()->nextMode = 1;
}

void TumbleCarFlags::goSitemap() {
    control.m_enterMap = true;
}

void TumbleCarFlags::goTop() {
    control.m_returnToRoot = true;
}

void TumbleCarActions::goRace() {
    GarageSession *s = getSession();
    s->nextMode = s->raceMode;
    getGarage()->days++;
}

void TumbleCarActions::goPreview() {
    getSession()->nextMode = 5;
}

void TumbleCarActions::goLicense(const char *code) {
    GarageSession *s = getSession();
    sessionSlots(s)->setName(code);
    s->nextMode = 6;
    getGarage()->days++;
}

void TumbleCarActions::goMachineTest(const char *code) {
    GarageSession *s = getSession();
    sessionSlots(s)->setName(code);
    s->nextMode = 7;
    getGarage()->days++;
}

void TumbleCarHelpers::startEventAndCount(const char *eventId) {
    GarageSession *session = getSession();
    StatusSlots *slots = sessionSlots(session);
    slots->setName("ATAF0001");
    session->nextMode = 8;
    setStatusSlotsSecondaryName(reinterpret_cast<unsigned int>(slots), eventId);
    getGarage()->days += 1;
}

void TumbleCarActions::goReplayTheater() {
    getSession()->nextMode = 11;
}

void TumbleCarActions::goDemonstration() {
    getSession()->nextMode = 12;
}

void TumbleCarActions::goLogger() {
    getSession()->nextMode = 13;
}

void TumbleCarActions::goLoadGameMenu() {
    getSession()->nextMode = 26;
}

void TumbleCarActions::goSaveGameMenu() {
    getSession()->nextMode = 25;
}

void TumbleCarActions::goFileOperation() {
    getSession()->nextMode = 24;
}

void TumbleCarActions::goOption() {
    getSession()->nextMode = 9;
}

void TumbleCarActions::goSetting() {
    getSession()->nextMode = 10;
}

void TumbleCarActions::goTrade() {
    getSession()->nextMode = 29;
}

void TumbleCarActions::goSaveInHome() {
    getSession()->nextMode = 30;
}

void TumbleCarActions::setFocusParts(const char *code) {
    GarageSession *s = getSession();
    s->focusedPart = lookupPartIdByName(code);
}

} // namespace gt2k_menu

void purchaseSelectedCarPart() {
    GarageCarRecord *entry = savedGarageSelectedCar(reinterpret_cast<unsigned int>(gt2k_game::getGameStatus()));
    int part = getSession()->focusedPart;
    unsigned char *car = entry->info;
    reinterpret_cast<CarInformationFlags *>(car)->set(part);
    getGarage()->money += -reinterpret_cast<const CarParts *>(car)->lookup(part);
}

namespace gt2k_menu {

void TumbleCarHelpers::buyAllOwnedSetParts() {
    GarageCarRecord *car = savedGarageSelectedCar(reinterpret_cast<unsigned int>(gt2k_game::getGameStatus()));
    unsigned char *spec = car->info;
    for (int i = 58; i < 65; ++i) {
        if (reinterpret_cast<const CarParts *>(spec)->hasPart(i) &&
            !reinterpret_cast<const CarInformationFlags *>(spec)->test(i)) {
            reinterpret_cast<CarInformationFlags *>(spec)->set(i);
            TuningGarage *garage = getGarage();
            int price = reinterpret_cast<const CarParts *>(spec)->lookup(i);
            garage->money += (long long)(-price);
        }
    }
}

void installSelectedCarPart(unsigned char *control) {
    GarageCarRecord *entry = savedGarageSelectedCar(reinterpret_cast<unsigned int>(gt2k_game::getGameStatus()));
    unsigned char *garage = entry->info;
    int power;
    int rpm;
    carEntryPower(reinterpret_cast<GarageCarEntry *>(entry), &power, &rpm);
    reinterpret_cast<CarWashInstallControl *>(control)->power = power;

    int partId = getSession()->focusedPart;
    installCarPart(garage, partId);

    if (partId == 56) {
        installCarPart(garage, 67);
    } else if (partId == 57) {
        installCarPart(garage, 68);
    } else if (partId == 58) {
        installCarPart(garage, 69);
    } else if (partId == 59) {
        installCarPart(garage, 70);
    } else if (partId == 60) {
        installCarPart(garage, 71);
    } else if (partId == 61) {
        installCarPart(garage, 72);
    } else if (partId == 62) {
        installCarPart(garage, 73);
    } else if (partId == 63) {
        installCarPart(garage, 74);
    } else if (partId == 64) {
        installCarPart(garage, 75);
    } else if (partId == 65) {
        installCarPart(garage, 76);
    }
}

void TumbleCarHelpers::buyAndEquipFocusedPart() {
    GarageCarRecord *car = savedGarageSelectedCar(reinterpret_cast<unsigned int>(gt2k_game::getGameStatus()));
    int power;
    int rpm;
    carEntryPower(reinterpret_cast<GarageCarEntry *>(car), &power, &rpm);
    unsigned char *spec = car->info;
    fittedPartId = power;
    int partId = getSession()->focusedPart;
    reinterpret_cast<CarInformationFlags *>(spec)->set(partId);
    TuningGarage *garage = getGarage();
    int price = reinterpret_cast<const CarParts *>(spec)->lookup(partId);
    garage->money += (long long)(-price);
    installCarPart(spec, partId);
}

void TumbleCarModes::setSortColor() {
    gtmodeSortMode(control) = SortColor;
}

void TumbleCarModes::setSortDate() {
    gtmodeSortMode(control) = SortDate;
}

void TumbleCarModes::setSortDistance() {
    gtmodeSortMode(control) = SortDistance;
    control.m_sortCaption.setValue(3);
}

void TumbleCarModes::setSortMaker() {
    gtmodeSortMode(control) = SortMaker;
    control.m_sortCaption.setValue(2);
}

void TumbleCarModes::setSortName() {
    gtmodeSortMode(control) = SortName;
}

void TumbleCarModes::setSortPower() {
    gtmodeSortMode(control) = SortPower;
    control.m_sortCaption.setValue(0);
}

void TumbleCarModes::setSortPrice() {
    gtmodeSortMode(control) = SortPrice;
    control.m_sortCaption.setValue(1);
}

void TumbleCarModes::setSortDrive() {
    gtmodeSortMode(control) = SortDrive;
    control.m_sortCaption.setValue(4);
}

void TumbleCarModes::setSortAspiration() {
    gtmodeSortMode(control) = SortAspiration;
    control.m_sortCaption.setValue(5);
}

void startCarWash(unsigned char *control) {
    CarWashOwner *owner = &reinterpret_cast<CarWashControl *>(control)->owner;
    GarageSession *session = getSession();
    CarWashModel *model = static_cast<CarWashModel *>(session->currentCarBody);
    Object *parent = owner->parent;
    float *angle = &model->angle;
    TumbleCar *wash = new TumbleCar(model, owner, angle);
    wash->attachTo(parent);
    int price = lookupServicePrice(getCourseDatabase(), "car_wash");
    getGarage()->money += (long long)(-price);
    getSession()->currentCar->engine.setWear(0.0f);
}

void TumbleCarActions::oilChange() {
    if (control.m_oilCylinder != 0) {
        control.m_oilCylinder->activate();
    }
    int price = lookupServicePrice(getCourseDatabase(), "oil_change");
    TuningGarage *g = getGarage();
    g->money += (long long)(-price);
    getSession()->currentCar->engine.changeOil();
}

void TumbleCarFlags::setFocusReplayTheater() {
    control.m_entryPage = 2;
}

} // namespace gt2k_menu

// The page event "check_ride_car" has nothing left to do.
extern "C" void checkRideCarNoop() {}

namespace gt2k_menu {

void ev_setCarCode(void *, PageCommand *, int, PageResources *) __asm__("setCarCode__Q29gt2k_menu16TumbleCarActionsPCc");
void ev_setRaceCode(void *, PageCommand *, int, PageResources *) __asm__("setRaceCode__Q29gt2k_menu16TumbleCarActionsPCc");
void ev_setRaceCodeChamp(void *, PageCommand *, int, PageResources *) __asm__("setRaceCodeChamp__Q29gt2k_menu16TumbleCarActionsPCc");
void ev_setRaceCodeSpot(void *, PageCommand *, int, PageResources *) __asm__("setRaceCodeSpot__Q29gt2k_menu16TumbleCarActionsPCc");
void ev_setRaceCodeInfo(void *, PageCommand *, int, PageResources *) __asm__("setRaceCodeInfo__Q29gt2k_menu16TumbleCarActions");
void ev_selectGarageCar(void *, PageCommand *, int, PageResources *) __asm__("selectGarageCar__Q29gt2k_menu16TumbleCarHelpers");
void ev_discardGarageCar(void *, PageCommand *, int, PageResources *) __asm__("discardGarageCar__Q29gt2k_menu16TumbleCarHelpers");
void ev_buyCurrentCarColor(void *, PageCommand *, int, PageResources *) __asm__("buyCurrentCarColor__Q29gt2k_menu16TumbleCarHelpers");
void ev_selectWheelItem(void *, PageCommand *, int, PageResources *) __asm__("selectWheelItem__Q29gt2k_menu16TumbleCarHelpers");
void ev_equipSelectedWheel(void *, PageCommand *, int, PageResources *) __asm__("equipSelectedWheel__Q29gt2k_menu16TumbleCarHelpers");
void ev_setFocusWheelCode(void *, PageCommand *, int, PageResources *) __asm__("setFocusWheelCode__Q29gt2k_menu16TumbleCarActions");
void ev_goSitemap(void *, PageCommand *, int, PageResources *) __asm__("goSitemap__Q29gt2k_menu14TumbleCarFlags");
void ev_goTop(void *, PageCommand *, int, PageResources *) __asm__("goTop__Q29gt2k_menu14TumbleCarFlags");
void ev_goLicense(void *, PageCommand *, int, PageResources *) __asm__("goLicense__Q29gt2k_menu16TumbleCarActionsPCc");
void ev_goMachineTest(void *, PageCommand *, int, PageResources *) __asm__("goMachineTest__Q29gt2k_menu16TumbleCarActionsPCc");
void ev_startEventAndCount(void *, PageCommand *, int, PageResources *) __asm__("startEventAndCount__Q29gt2k_menu16TumbleCarHelpersPCc");
void ev_setFocusParts(void *, PageCommand *, int, PageResources *) __asm__("setFocusParts__Q29gt2k_menu16TumbleCarActionsPCc");
void ev_buyAndEquipFocusedPart(void *, PageCommand *, int, PageResources *) __asm__("buyAndEquipFocusedPart__Q29gt2k_menu16TumbleCarHelpers");
void ev_setSortColor(void *, PageCommand *, int, PageResources *) __asm__("setSortColor__Q29gt2k_menu14TumbleCarModes");
void ev_setSortDate(void *, PageCommand *, int, PageResources *) __asm__("setSortDate__Q29gt2k_menu14TumbleCarModes");
void ev_setSortDistance(void *, PageCommand *, int, PageResources *) __asm__("setSortDistance__Q29gt2k_menu14TumbleCarModes");
void ev_setSortMaker(void *, PageCommand *, int, PageResources *) __asm__("setSortMaker__Q29gt2k_menu14TumbleCarModes");
void ev_setSortName(void *, PageCommand *, int, PageResources *) __asm__("setSortName__Q29gt2k_menu14TumbleCarModes");
void ev_setSortPower(void *, PageCommand *, int, PageResources *) __asm__("setSortPower__Q29gt2k_menu14TumbleCarModes");
void ev_setSortPrice(void *, PageCommand *, int, PageResources *) __asm__("setSortPrice__Q29gt2k_menu14TumbleCarModes");
void ev_setSortDrive(void *, PageCommand *, int, PageResources *) __asm__("setSortDrive__Q29gt2k_menu14TumbleCarModes");
void ev_setSortAspiration(void *, PageCommand *, int, PageResources *) __asm__("setSortAspiration__Q29gt2k_menu14TumbleCarModes");
void ev_oilChange(void *, PageCommand *, int, PageResources *) __asm__("oilChange__Q29gt2k_menu16TumbleCarActions");
void ev_setFocusReplayTheater(void *, PageCommand *, int, PageResources *) __asm__("setFocusReplayTheater__Q29gt2k_menu14TumbleCarFlags");

extern PageEvent gtmodePageEvents[];

PageEvent gtmodePageEvents[54] = {
    PageEvent("buy_all_tires", &TumbleCarHelpers::buyAllOwnedSetParts),
    PageEvent("buy_car", ev_buyCurrentCarColor),
    PageEvent("buy_fit_parts", ev_buyAndEquipFocusedPart),
    PageEvent("buy_guest_car", &TumbleCarActions::buyGuestCar),
    PageEvent("buy_parts", purchaseSelectedCarPart),
    PageEvent("buy_wheel", &TumbleCarActions::buyWheel),
    PageEvent("change_wheel", ev_equipSelectedWheel),
    PageEvent("check_ride_car", checkRideCarNoop),
    PageEvent("clear_focus_car", &TumbleCarActions::clearFocusCar),
    PageEvent("clear_race_code", &TumbleCarActions::clearRaceCode),
    PageEvent("fit_parts", installSelectedCarPart),
    PageEvent("fit_wheel", selectGarageWheel),
    PageEvent("go_arcade_menu", &TumbleCarActions::goArcadeMenu),
    PageEvent("go_demonstration", &TumbleCarActions::goDemonstration),
    PageEvent("go_file_operation", &TumbleCarActions::goFileOperation),
    PageEvent("go_free_run", ev_startEventAndCount),
    PageEvent("go_license", ev_goLicense),
    PageEvent("go_load_game_menu", &TumbleCarActions::goLoadGameMenu),
    PageEvent("go_logger", &TumbleCarActions::goLogger),
    PageEvent("go_machine_test", ev_goMachineTest),
    PageEvent("go_option", &TumbleCarActions::goOption),
    PageEvent("go_preview", &TumbleCarActions::goPreview),
    PageEvent("go_race", &TumbleCarActions::goRace),
    PageEvent("go_replay_theater", &TumbleCarActions::goReplayTheater),
    PageEvent("go_save_game_menu", &TumbleCarActions::goSaveGameMenu),
    PageEvent("go_save_in_home", &TumbleCarActions::goSaveInHome),
    PageEvent("go_setting", &TumbleCarActions::goSetting),
    PageEvent("go_sitemap", ev_goSitemap),
    PageEvent("go_top", ev_goTop),
    PageEvent("go_trade", &TumbleCarActions::goTrade),
    PageEvent("oil_change", ev_oilChange),
    PageEvent("ride_car", &TumbleCarActions::rideCar),
    PageEvent("sell_car", &TumbleCarActions::sellCar),
    PageEvent("set_car_code", ev_setCarCode),
    PageEvent("set_focus_parts", ev_setFocusParts),
    PageEvent("set_focus_replay_theater", ev_setFocusReplayTheater),
    PageEvent("set_focus_wheel", ev_selectWheelItem),
    PageEvent("set_focus_wheel_code", ev_setFocusWheelCode),
    PageEvent("set_garage_car", ev_selectGarageCar),
    PageEvent("set_garage_car_trade", ev_discardGarageCar),
    PageEvent("set_race_code", ev_setRaceCode),
    PageEvent("set_race_code_champ", ev_setRaceCodeChamp),
    PageEvent("set_race_code_info", ev_setRaceCodeInfo),
    PageEvent("set_race_code_spot", ev_setRaceCodeSpot),
    PageEvent("sort_aspiration", ev_setSortAspiration),
    PageEvent("sort_color", ev_setSortColor),
    PageEvent("sort_date", ev_setSortDate),
    PageEvent("sort_distance", ev_setSortDistance),
    PageEvent("sort_drive", ev_setSortDrive),
    PageEvent("sort_maker", ev_setSortMaker),
    PageEvent("sort_name", ev_setSortName),
    PageEvent("sort_power", ev_setSortPower),
    PageEvent("sort_price", ev_setSortPrice),
    PageEvent("wash_car", startCarWash),
};

extern const int gtmodePageEventCount = 54;

} // namespace gt2k_menu
