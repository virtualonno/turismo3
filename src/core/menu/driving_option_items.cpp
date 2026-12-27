#include "core/menu/operator_base.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#include "core/menu/operator_list.h"
#include "core/menu/transitive_ex.h"
#include "core/menu/smart_index_double_range.h"
#include "core/camera/menu_car_camera.h"
#include "core/menu/arcade_control.h"
#include "core/menu/arcade_item_owners.h"
#include "core/menu/arcade_labels.h"
#include "core/menu/car_model_object.h"
#include "core/menu/circle_gauge.h"
#include "core/menu/control_base.h"
#include "core/menu/driving_options.h"
#include "core/menu/game_status_owner.h"
#include "core/menu/mpeg_surface.h"
#include "core/menu/object.h"
#include "core/menu/page_manager.h"
#include "core/menu/page_movies.h"
#include "core/menu/player_panels.h"
#include "core/menu/records_menu_arg.h"
#include "core/menu/records_navigation.h"
#include "core/menu/scroll_loop.h"
#include "core/menu/selection_cursor_host.h"
#include "core/menu/smart_index.h"
#include "core/system/pdistd_print_format.h"
#include "gt3/edition.h"

void playMenuSe(int soundId);
void setCarBodyColor(void *body, int color);
int savedGarageCarCount(unsigned int garage);
void createAsyncLoadBuffer(int size);
void releaseAsyncLoadBuffer();
void clearCarSlotFlags();
extern "C" int setPageMode(int);
extern "C" void playPageMovie(MpegSurface *, const void *);

struct TransitiveObj;

namespace gt2k_menu {

extern MpegSurface g_mpegSurface;

void animateScroll(TransitiveObj *target);

struct PlayerSelection {
    virtual ~PlayerSelection();
    typedef void (PlayerSelection::*Update)(int);
    typedef int (PlayerSelection::*Restricted)(int, int);
    int handleInput(int player, int *result, PlayerInput *pad, SmartIndexT<int> *index,
                    Update update, Restricted restricted, SmartIndexT<int> *color, Update recolor);
};

extern const MiniFormatter playerClassFormatters[];
extern const PlayerSelection::Update classBadgeUpdates[];
extern const PlayerSelection::Restricted classRestrictions[];
extern const MiniFormatter playerCarFormatters[];
extern const PlayerSelection::Update carUpdates[];
extern const PlayerSelection::Restricted carRestrictions[];
extern const PlayerSelection::Update colorUpdates[];
extern const PlayerSelection::Update transmissionUpdates[];
extern const PlayerSelection::Restricted noRestrictions[];
extern const PlayerSelection::Update handlingUpdates[];

/* Work around an uninitialized IS_SIGNATURE flag bug in ee-gcc 2.95.2 (991111)
 * on PlayerSelection::Update() temporaries while preserving the exact 8-byte
 * zeroed aggregate passed on the stack to handleInput. */
struct NullUpdate {
    PlayerSelection::Update fn;
};

extern "C" int handleInputNoRecolor(
    PlayerSelection *, int, int *, PlayerInput *, SmartIndexT<int> *,
    PlayerSelection::Update, PlayerSelection::Restricted, SmartIndexT<int> *, NullUpdate)
    __asm__("handleInput__Q29gt2k_menu15PlayerSelectioniPiPQ29gt2k_menu11PlayerInputPQ29gt2k_menut11SmartIndexT1ZiPMQ29gt2k_menu15PlayerSelectionFPQ29gt2k_menu15PlayerSelectioni_vPMQ29gt2k_menu15PlayerSelectionFPQ29gt2k_menu15PlayerSelectionii_iT4T5");

static inline void dismiss(OptionIndicator **slot) {
    animateScroll(reinterpret_cast<TransitiveObj *>(*slot));
    *slot = 0;
}

static inline void killSlot(TransitiveObj **slot) {
    reinterpret_cast<Object *>(*slot)->markDead();
    *slot = 0;
}

static inline void dismissSlot(TransitiveObj **slot) {
    animateScroll(*slot);
    *slot = 0;
}

CarModelObject *PlayerPanels::createCarModel(const char *key, int player) {
    SmartIndexT<int> &color = player != 2 ? first.color : second.color;
    void *preview = player != 2 ? &firstPreview : &secondPreview;
    int mode = player != 2 ? 1 : 2;
    Item *&host = player != 2 ? firstHost : secondHost;
    CarModelObject *model = new CarModelObject(
        *reinterpret_cast<int *>(reinterpret_cast<char *>(host) + 204), preview,
        player == 2, previewSlots[player == 2]);
    model->mode = mode;
    model->setPreviewKey(key);
    setCarBodyColor(model, color.rawValue());
    void *entry = reinterpret_cast<ArcadeControl *>(this)->garageCar(player);
    if (entry) {
        reinterpret_cast<GarageWheelModel *>(model)->setWheelName(
            carEntrySetting(reinterpret_cast<GarageEntryView *>(entry)));
    }
    *reinterpret_cast<float *>(reinterpret_cast<char *>(model) + 24) =
        *reinterpret_cast<float *>(reinterpret_cast<char *>(host) + 24);
    return model;
}

int PlayerSelection::handleInput(int player, int *result, PlayerInput *pad, SmartIndexT<int> *index,
                                 Update update, Restricted restricted, SmartIndexT<int> *color, Update recolor) {
    int done = 0;
    if (pad->left || pad->right) {
        int moved = 0;
        if (pad->left) moved = index->move(-1);
        else if (pad->right) moved = index->move(1);
        if (moved) {
            playMenuSe(10);
            if (update) (this->*update)(player);
        } else playMenuSe(4);
    } else if (color && (pad->up || pad->down)) {
        int moved = 0;
        if (pad->up) moved = color->move(-1);
        else if (pad->down) moved = color->move(1);
        if (moved) {
            playMenuSe(3);
            if (recolor) (this->*recolor)(player);
        } else playMenuSe(4);
    } else if (pad->accept || pad->cancel) {
        if (pad->accept && restricted && (this->*restricted)(index->rawValue(), player)) {
            playMenuSe(4);
        } else if (pad->accept) {
            playMenuSe(5);
            *result = 1;
            done = 1;
        } else if (pad->cancel) {
            playMenuSe(1);
            *result = 0;
            done = 1;
        }
    }
    return done;
}

extern "C" {
void slot_formatClassMini() __asm__("formatClassMini__CQ29gt2k_menu13ArcadeControlPci");
void slot_updateClassBadge() __asm__("updateClassBadge__Q29gt2k_menu12PlayerPanelsi");
void slot_classRestricted() __asm__("classRestricted__Q29gt2k_menu13ArcadeControlii");
void slot_formatCarMini() __asm__("formatCarMini__Q29gt2k_menu12ArcadeLabelsPcii");
void slot_refreshCar() __asm__("refreshCar__Q29gt2k_menu12PlayerPanelsi");
void slot_carRestricted() __asm__("carRestricted__Q29gt2k_menu13ArcadeControlii");
void slot_applyBodyColor() __asm__("applyBodyColor__Q29gt2k_menu13ArcadeControli");
void slot_updateTransmission() __asm__("updateTransmission__Q29gt2k_menu14DrivingOptionsi");
void slot_updateHandling() __asm__("updateHandling__Q29gt2k_menu14DrivingOptionsi");
}

struct MemberFnSlot {
    short delta, index;
    void (*fn)();
};

extern const MemberFnSlot playerClassFormattersSlot __asm__("_9gt2k_menu$playerClassFormatters");
const MemberFnSlot playerClassFormattersSlot __attribute__((aligned(8), section(".sdata"))) = {
    0, -1, slot_formatClassMini
};

void PlayerPanels::openClass(int player) {
    ArcadeControl *arcade = reinterpret_cast<ArcadeControl *>(this);
    Item *&title = player != 2 ? firstTitle : secondTitle;
    MiniCursor *&cursor = player != 2 ? firstCursor : secondCursor;
    SmartIndexT<int> &index = player != 2 ? first.category : second.category;
    const char *name = player != 2 ? "mini_cars" : "mini_cars_2p";
    const void *resources = page.getResources();
    Object *parent = page.root();
    cursor = createTrialMiniCursor(reinterpret_cast<SelectionCursorHost *>(this), name, index,
                                   playerClassFormatters[0], player);
    reinterpret_cast<ItemSlotOwner *>(cursor)->setItemB("class_x", resources);
    cursor->attachTo(parent);
    if (arcade->isCategoryTwo()) {
        cursor->setSlotValue(0, 1);
        cursor->setSlotValue(1, 1);
        cursor->setSlotValue(2, 1);
        cursor->setSlotValue(3, 1);
        if (index.rawValue() < 4) index.setValue(4);
    } else {
        cursor->setSlotValue(4, 1);
        if (index.rawValue() == 4) index.setValue(0);
    }
    if (savedGarageCarCount(reinterpret_cast<unsigned int>(gt2k_game::getGameStatus())) <= 0)
        cursor->setSlotValue(5, 1);
    if (savedGarageCarCount(reinterpret_cast<unsigned int>(gt2k_game::getGameStatusOwner()->get())) <= 0)
        cursor->setSlotValue(6, 1);
    const char *resource = arcade->classResource(index.rawValue());
    char logo[64];
    pdistd::sprintf(logo, "%s_logo", resource);
    title = new Item(logo, resources);
    title->m_scaleX *= 0.75f;
    title->m_scaleY *= 0.75f;
    if (player == 2) {
        MenuSpring *x = &title->m_posX;
        x->setPosition(640.0f - x->position);
    }
    title->attachTo(parent);
}

void PlayerPanels::closeClass(int player) {
    Item **logo = reinterpret_cast<Item **>(player != 2 ? &firstCursor : &secondCursor);
    animateScroll(reinterpret_cast<TransitiveObj *>(*logo));
    *logo = 0;
    TransitiveObj **title = reinterpret_cast<TransitiveObj **>(player != 2 ? &firstTitle : &secondTitle);
    animateScroll(*title);
    *title = 0;
}

void PlayerPanels::updateClassBadge(int player) {
    Item **slot = (player == 2) ? &secondTitle : &firstTitle;
    int *selPtr = (player != 2) ? reinterpret_cast<int *>(&first.category) : reinterpret_cast<int *>(&second.category);
    const void *arg = page.getResources();
    Object *parent = page.root();
    animateScroll(reinterpret_cast<TransitiveObj *>(*slot));
    const char *res = reinterpret_cast<const ArcadeControl *>(this)->classResource(*selPtr);
    char buf[64];
    pdistd::sprintf(buf, "%s_logo", res);
    *slot = new Item(buf, arg);
    (*slot)->m_scaleX *= 0.75f;
    (*slot)->m_scaleY *= 0.75f;
    if (player == 2) {
        MenuSpring *p = &(*slot)->m_posX;
        int *flags = reinterpret_cast<int *>(&p->force);
        *flags = 0;
        p->velocity = 0.0f;
        p->position = 640.0f - p->position;
    }
    (*slot)->attachTo(parent);
}

extern const MemberFnSlot classBadgeUpdatesSlot __asm__("_9gt2k_menu$classBadgeUpdates");
const MemberFnSlot classBadgeUpdatesSlot __attribute__((aligned(8), section(".sdata"))) = {
    0, -1, slot_updateClassBadge
};
extern const MemberFnSlot classRestrictionsSlot __asm__("_9gt2k_menu$classRestrictions");
const MemberFnSlot classRestrictionsSlot __attribute__((aligned(8), section(".sdata"))) = {
    0, -1, slot_classRestricted
};

int PlayerPanels::classInput(int *result, int player) {
    PlayerSelection *selection = reinterpret_cast<PlayerSelection *>(this);
    int done;
    if (player != 2)
        done = handleInputNoRecolor(selection, player, result, &pad1, &first.category,
                                    classBadgeUpdates[0], classRestrictions[0], 0, NullUpdate());
    else
        done = handleInputNoRecolor(selection, 2, result, &pad2, &second.category,
                                    classBadgeUpdates[0], classRestrictions[0], 0, NullUpdate());
    return done;
}

static char kOpenCarStorage[8] __asm__("kOpenCarStorage.driving_option_items") __attribute__((aligned(8), section(".sdata"))) = "car";
extern const char kOpenCarName[] __asm__("kOpenCarStorage.driving_option_items");

void PlayerPanels::openCar(int player) {
    SmartIndexT<int> *index = player != 2 ? &first.car : &second.car;
    Item *&title = player != 2 ? firstTitle : secondTitle;
    Item *&host = player != 2 ? firstHost : secondHost;
    CarModelObject *&model = player != 2 ? firstModel : secondModel;
    ArcadeLabels *labels = reinterpret_cast<ArcadeLabels *>(this);
    index->setRange(0, labels->carCount(player));
    index->setValue(0);
    const void *resources = page.getResources();
    Object *parent = page.root();
    index->setClamp(ClampIndex);
    const char *key = labels->carKey(player, -1);
    reinterpret_cast<ArcadePreviewOwner *>(this)->applyPreviewCar(player);
    labels->configurePlayerColors(player);
    const char *name = labels->carResource(key);
    title = new Item(name, resources);
    title->m_scaleX *= 0.75f;
    title->m_scaleY *= 0.75f;
    if (player == 2) {
        MenuSpring *x = &title->m_posX;
        x->setPosition(640.0f - x->position);
    }
    title->attachTo(parent);
    host = new Item(kOpenCarName, resources);
    host->m_visible = 0;
    host->attachTo(parent);
    model = createCarModel(key, player);
    model->attachTo(parent);
}

static char kSpecSpeedStorage[8] __asm__("kSpecSpeedStorage.driving_option_items") __attribute__((aligned(8), section(".sdata"))) = "speed";
extern const char kSpecSpeedName[] __asm__("kSpecSpeedStorage.driving_option_items");
extern const MemberFnSlot playerCarFormattersSlot __asm__("_9gt2k_menu$playerCarFormatters");
const MemberFnSlot playerCarFormattersSlot __attribute__((aligned(8), section(".sdata"))) = {
    0, -1, slot_formatCarMini
};
static char kCarXStorage[8] __asm__("kCarXStorage.driving_option_items") __attribute__((aligned(8), section(".sdata"))) = "car_x";
extern const char kCarXName[] __asm__("kCarXStorage.driving_option_items");

void PlayerPanels::openSpecifications(int player) {
    ArcadeLabels *labels = reinterpret_cast<ArcadeLabels *>(this);
    ArcadeSpecOwner *spec = reinterpret_cast<ArcadeSpecOwner *>(this);
    MiniCursor *&cursor = player != 2 ? firstCarCursor : secondCarCursor;
    SmartIndexT<int> &index = player != 2 ? first.car : second.car;
    const char *name = player != 2 ? "mini_cars" : "mini_cars_2p";
    CarPreviewColorManager *preview1 = &firstPreview;
    CarPreviewColorManager *preview2 = &secondPreview;
    CarPreviewColorManager *preview = player == 2 ? preview2 : preview1;
    Item *&chip = player != 2 ? firstChip : secondChip;
    Item *&drive = player != 2 ? firstDrive : secondDrive;
    Item *&power = player != 2 ? firstSpecs.power : secondSpecs.power;
    Item *&torque = player != 2 ? firstSpecs.torque : secondSpecs.torque;
    Item *&handling = player != 2 ? firstSpecs.handling : secondSpecs.handling;
    Item *&speed = player != 2 ? firstSpecs.speed : secondSpecs.speed;
    Item *&acceleration = player != 2 ? firstSpecs.acceleration : secondSpecs.acceleration;
    CircleGauge *&handlingGauge = player != 2 ? firstSpecs.handlingGauge : secondSpecs.handlingGauge;
    CircleGauge *&speedGauge = player != 2 ? firstSpecs.speedGauge : secondSpecs.speedGauge;
    CircleGauge *&accelerationGauge = player != 2 ? firstSpecs.accelerationGauge : secondSpecs.accelerationGauge;
    const char *handlingName = player != 2 ? "handling" : "handling_2p";
    const char *speedName = player != 2 ? kSpecSpeedName : "speed_2p";
    const char *accelerationName = player != 2 ? "acceleration" : "acceleration_2p";
    const char *handlingGaugeName = player != 2 ? "handling_gauge" : "handling_gauge_2p";
    const char *speedGaugeName = player != 2 ? "speed_gauge" : "speed_gauge_2p";
    const char *accelerationGaugeName = player != 2 ? "acceleration_gauge" : "acceleration_gauge_2p";
    const void *resources = page.getResources();
    Object *parent = page.root();
    reinterpret_cast<ArcadePreviewOwner *>(this)->applyPreviewCar(player);
    labels->configurePlayerColors(player);
    cursor = createTrialMiniCursor(reinterpret_cast<SelectionCursorHost *>(this), name, index,
                                   playerCarFormatters[0], player);
    reinterpret_cast<ItemSlotOwner *>(cursor)->setItemB(kCarXName, resources);
    for (int i = 0; i < index.getRange(); ++i) {
        if (labels->carRestricted(i, player)) cursor->setSlotValue(i, 1);
    }
    cursor->attachTo(parent);
    chip = reinterpret_cast<ArcadeColorChipOwner *>(this)->createColorChipItem(player);
    chip->attachTo(parent);
    drive = reinterpret_cast<ArcadeDriveLayoutOwner *>(this)->createDriveLayoutItem(player);
    drive->attachTo(parent);
    power = spec->createPowerLabel(player);
    power->attachTo(parent);
    torque = spec->createTorqueLabel(player);
    torque->attachTo(parent);
    handling = spec->createDrivetrainSpecItem(handlingName);
    handling->attachTo(parent);
    speed = spec->createDrivetrainSpecItem(speedName);
    speed->attachTo(parent);
    acceleration = spec->createDrivetrainSpecItem(accelerationName);
    acceleration->attachTo(parent);
    handlingGauge = new CircleGauge(reinterpret_cast<ShowRoomCar *>(preview), handlingGaugeName, resources, 0);
    handlingGauge->attachTo(parent);
    speedGauge = new CircleGauge(reinterpret_cast<ShowRoomCar *>(preview), speedGaugeName, resources, 1);
    speedGauge->attachTo(parent);
    accelerationGauge = new CircleGauge(reinterpret_cast<ShowRoomCar *>(preview), accelerationGaugeName, resources, 2);
    accelerationGauge->attachTo(parent);
}

void PlayerPanels::closeSpecifications(int player) {
    TransitiveObj **slot0 = reinterpret_cast<TransitiveObj **>(player != 2 ? &firstCarCursor : &secondCarCursor);
    TransitiveObj **slot1 = reinterpret_cast<TransitiveObj **>(player != 2 ? &firstChip : &secondChip);
    TransitiveObj **slot2 = reinterpret_cast<TransitiveObj **>(player != 2 ? &firstDrive : &secondDrive);
    TransitiveObj **slot3 = reinterpret_cast<TransitiveObj **>(player != 2 ? &firstSpecs.power : &secondSpecs.power);
    TransitiveObj **slot4 = reinterpret_cast<TransitiveObj **>(player != 2 ? &firstSpecs.torque : &secondSpecs.torque);
    TransitiveObj **slot5 = reinterpret_cast<TransitiveObj **>(player != 2 ? &firstSpecs.handling : &secondSpecs.handling);
    TransitiveObj **slot6 = reinterpret_cast<TransitiveObj **>(player != 2 ? &firstSpecs.speed : &secondSpecs.speed);
    TransitiveObj **slot7 = reinterpret_cast<TransitiveObj **>(player != 2 ? &firstSpecs.acceleration : &secondSpecs.acceleration);
    TransitiveObj **slot8 = reinterpret_cast<TransitiveObj **>(player != 2 ? &firstSpecs.handlingGauge : &secondSpecs.handlingGauge);
    TransitiveObj **slot9 = reinterpret_cast<TransitiveObj **>(player != 2 ? &firstSpecs.speedGauge : &secondSpecs.speedGauge);
    TransitiveObj **slot10 = reinterpret_cast<TransitiveObj **>(player != 2 ? &firstSpecs.accelerationGauge : &secondSpecs.accelerationGauge);
#if !GT3_DUAL_MPEG_RPC
    dismissSlot(slot0);
#else
    killSlot(slot0);
#endif
    dismissSlot(slot1);
    dismissSlot(slot2);
    dismissSlot(slot3);
    dismissSlot(slot4);
    dismissSlot(slot5);
    dismissSlot(slot6);
    dismissSlot(slot7);
    dismissSlot(slot8);
    dismissSlot(slot9);
    dismissSlot(slot10);
}

void PlayerPanels::closeCar(int player) {
    TransitiveObj **title = reinterpret_cast<TransitiveObj **>(player != 2 ? &firstTitle : &secondTitle);
    TransitiveObj **name = reinterpret_cast<TransitiveObj **>(player != 2 ? &firstHost : &secondHost);
    TransitiveObj **body = reinterpret_cast<TransitiveObj **>(player != 2 ? &firstModel : &secondModel);
    animateScroll(*title);
    *title = 0;
    animateScroll(*name);
    *name = 0;
    animateScroll(*body);
    *body = 0;
}

void PlayerPanels::refreshCar(int player) {
    ArcadeLabels *labels = reinterpret_cast<ArcadeLabels *>(this);
    ArcadeSpecOwner *spec = reinterpret_cast<ArcadeSpecOwner *>(this);
    Item *&title = player != 2 ? firstTitle : secondTitle;
    CarModelObject *&model = player != 2 ? firstModel : secondModel;
    CarModelObject *&other = player != 2 ? secondModel : firstModel;
    CarPreviewColorManager *preview1 = &firstPreview;
    CarPreviewColorManager *preview2 = &secondPreview;
    CarPreviewColorManager *preview = player == 2 ? preview2 : preview1;
    SmartIndexT<int> &color = player != 2 ? first.color : second.color;
    Item *&chip = player != 2 ? firstChip : secondChip;
    Item *&drive = player != 2 ? firstDrive : secondDrive;
    Item *&power = player != 2 ? firstSpecs.power : secondSpecs.power;
    Item *&torque = player != 2 ? firstSpecs.torque : secondSpecs.torque;
    Item *&handling = player != 2 ? firstSpecs.handling : secondSpecs.handling;
    Item *&speed = player != 2 ? firstSpecs.speed : secondSpecs.speed;
    Item *&acceleration = player != 2 ? firstSpecs.acceleration : secondSpecs.acceleration;
    CircleGauge *&handlingGauge = player != 2 ? firstSpecs.handlingGauge : secondSpecs.handlingGauge;
    CircleGauge *&speedGauge = player != 2 ? firstSpecs.speedGauge : secondSpecs.speedGauge;
    CircleGauge *&accelerationGauge = player != 2 ? firstSpecs.accelerationGauge : secondSpecs.accelerationGauge;
    const char *handlingName = player != 2 ? "handling" : "handling_2p";
    const char *speedName = player != 2 ? kSpecSpeedName : "speed_2p";
    const char *accelerationName = player != 2 ? "acceleration" : "acceleration_2p";
    const char *handlingGaugeName = player != 2 ? "handling_gauge" : "handling_gauge_2p";
    const char *speedGaugeName = player != 2 ? "speed_gauge" : "speed_gauge_2p";
    const char *accelerationGaugeName = player != 2 ? "acceleration_gauge" : "acceleration_gauge_2p";
    const void *resources = page.getResources();
    Object *parent = page.root();
    const char *key = labels->carKey(player, -1);
    reinterpret_cast<ArcadePreviewOwner *>(this)->applyPreviewCar(player);
    color.setValue(0);
    labels->configurePlayerColors(player);
    animateScroll(reinterpret_cast<TransitiveObj *>(title));
    const char *name = labels->carResource(key);
    title = new Item(name, resources);
    title->m_scaleX *= 0.75f;
    title->m_scaleY *= 0.75f;
    if (player == 2) {
        MenuSpring *x = &title->m_posX;
        x->setPosition(640.0f - x->position);
    }
    title->attachTo(parent);
    model->markDead();
    model = createCarModel(key, player);
    model->attachTo(parent);
    if (other) other->setPriority(model->priority() - 0.5f);
    animateScroll(reinterpret_cast<TransitiveObj *>(chip));
    chip = reinterpret_cast<ArcadeColorChipOwner *>(this)->createColorChipItem(player);
    chip->attachTo(parent);
    animateScroll(reinterpret_cast<TransitiveObj *>(drive));
    drive = reinterpret_cast<ArcadeDriveLayoutOwner *>(this)->createDriveLayoutItem(player);
    drive->attachTo(parent);
    animateScroll(reinterpret_cast<TransitiveObj *>(power));
    power = spec->createPowerLabel(player);
    power->attachTo(parent);
    animateScroll(reinterpret_cast<TransitiveObj *>(torque));
    torque = spec->createTorqueLabel(player);
    torque->attachTo(parent);
    animateScroll(reinterpret_cast<TransitiveObj *>(handling));
    handling = spec->createDrivetrainSpecItem(handlingName);
    handling->attachTo(parent);
    animateScroll(reinterpret_cast<TransitiveObj *>(speed));
    speed = spec->createDrivetrainSpecItem(speedName);
    speed->attachTo(parent);
    animateScroll(reinterpret_cast<TransitiveObj *>(acceleration));
    acceleration = spec->createDrivetrainSpecItem(accelerationName);
    acceleration->attachTo(parent);
    animateScroll(reinterpret_cast<TransitiveObj *>(handlingGauge));
    handlingGauge = new CircleGauge(reinterpret_cast<ShowRoomCar *>(preview), handlingGaugeName, resources, 0);
    handlingGauge->attachTo(parent);
    animateScroll(reinterpret_cast<TransitiveObj *>(speedGauge));
    speedGauge = new CircleGauge(reinterpret_cast<ShowRoomCar *>(preview), speedGaugeName, resources, 1);
    speedGauge->attachTo(parent);
    animateScroll(reinterpret_cast<TransitiveObj *>(accelerationGauge));
    accelerationGauge = new CircleGauge(reinterpret_cast<ShowRoomCar *>(preview), accelerationGaugeName, resources, 2);
    accelerationGauge->attachTo(parent);
}

void ArcadeControl::applyBodyColor(int player) {
    void **body = player != 2 ? &firstBody : &secondBody;
    int *color = player != 2 ? &firstColor : &secondColor;
    setCarBodyColor(*body, *color);
}

extern const MemberFnSlot carUpdatesSlot __asm__("_9gt2k_menu$carUpdates");
const MemberFnSlot carUpdatesSlot __attribute__((aligned(8), section(".sdata"))) = {
    0, -1, slot_refreshCar
};
extern const MemberFnSlot carRestrictionsSlot __asm__("_9gt2k_menu$carRestrictions");
const MemberFnSlot carRestrictionsSlot __attribute__((aligned(8), section(".sdata"))) = {
    0, -1, slot_carRestricted
};
extern const MemberFnSlot colorUpdatesSlot __asm__("_9gt2k_menu$colorUpdates");
const MemberFnSlot colorUpdatesSlot __attribute__((aligned(8), section(".sdata"))) = {
    0, -1, slot_applyBodyColor
};

int PlayerPanels::carInput(int *result, int player) {
    PlayerSelection *selection = reinterpret_cast<PlayerSelection *>(this);
    int done;
    if (player != 2)
        done = selection->handleInput(player, result, &pad1, &first.car,
                                      carUpdates[0], carRestrictions[0], &first.color, colorUpdates[0]);
    else
        done = selection->handleInput(2, result, &pad2, &second.car,
                                      carUpdates[0], carRestrictions[0], &second.color, colorUpdates[0]);
    return done;
}

void DrivingOptions::openTransmission(int player) {
    OptionIndicator *&autoOff = player != 2 ? first.autoOff : second.autoOff;
    OptionIndicator *&autoOn = player != 2 ? first.autoOn : second.autoOn;
    OptionIndicator *&manualOff = player != 2 ? first.manualOff : second.manualOff;
    OptionIndicator *&manualOn = player != 2 ? first.manualOn : second.manualOn;
    const char *names[] = {
        player != 2 ? "auto_no" : "auto_no_2p",
        player != 2 ? "auto_yes" : "auto_yes_2p",
        player != 2 ? "manu_no" : "manu_no_2p",
        player != 2 ? "manu_yes" : "manu_yes_2p"
    };
    const void *resources = page.getResources();
    Object *parent = page.root();
    autoOff = reinterpret_cast<OptionIndicator *>(new Item(names[0], resources));
    reinterpret_cast<Item *>(autoOff)->attachTo(parent);
    autoOn = reinterpret_cast<OptionIndicator *>(new Item(names[1], resources));
    reinterpret_cast<Item *>(autoOn)->attachTo(parent);
    manualOff = reinterpret_cast<OptionIndicator *>(new Item(names[2], resources));
    reinterpret_cast<Item *>(manualOff)->attachTo(parent);
    manualOn = reinterpret_cast<OptionIndicator *>(new Item(names[3], resources));
    reinterpret_cast<Item *>(manualOn)->attachTo(parent);
    updateTransmission(player);
}

void DrivingOptions::updateTransmission(int player) {
    int selection = *(player != 2 ? &firstTransmission : &secondTransmission);
    OptionIndicator *&autoOff = player != 2 ? first.autoOff : second.autoOff;
    OptionIndicator *&autoOn = player != 2 ? first.autoOn : second.autoOn;
    OptionIndicator *&manualOff = player != 2 ? first.manualOff : second.manualOff;
    OptionIndicator *&manualOn = player != 2 ? first.manualOn : second.manualOn;
    if (selection == 0) {
        autoOn->visible = 1;
        autoOff->visible = 0;
        manualOn->visible = 0;
        manualOff->visible = 1;
    } else {
        autoOn->visible = 0;
        autoOff->visible = 1;
        manualOn->visible = 1;
        manualOff->visible = 0;
    }
}

extern const MemberFnSlot transmissionUpdatesSlot __asm__("_9gt2k_menu$transmissionUpdates");
const MemberFnSlot transmissionUpdatesSlot __attribute__((aligned(8), section(".sdata"))) = {
    0, -1, slot_updateTransmission
};
extern const MemberFnSlot noRestrictionsSlot __asm__("_9gt2k_menu$noRestrictions");
const MemberFnSlot noRestrictionsSlot __attribute__((aligned(8), section(".sdata"))) = {
    0, 0, 0
};

int PlayerPanels::transmissionInput(int *result, int player) {
    PlayerSelection *selection = reinterpret_cast<PlayerSelection *>(this);
    int done;
    if (player != 2)
        done = handleInputNoRecolor(selection, player, result, &pad1, &first.transmission,
                                    transmissionUpdates[0], noRestrictions[0], 0, NullUpdate());
    else
        done = handleInputNoRecolor(selection, 2, result, &pad2, &second.transmission,
                                    transmissionUpdates[0], noRestrictions[0], 0, NullUpdate());
    return done;
}

void DrivingOptions::closeTransmission(int player) {
    OptionIndicator **autoOff = player != 2 ? &first.autoOff : &second.autoOff;
    OptionIndicator **autoOn = player != 2 ? &first.autoOn : &second.autoOn;
    OptionIndicator **manualOff = player != 2 ? &first.manualOff : &second.manualOff;
    OptionIndicator **manualOn = player != 2 ? &first.manualOn : &second.manualOn;
    dismiss(autoOff);
    dismiss(autoOn);
    dismiss(manualOff);
    dismiss(manualOn);
}

static char kDriNoStorage[8] __asm__("kDriNoStorage.driving_option_items") __attribute__((aligned(8), section(".sdata"))) = "dri_no";
extern const char kDriNoName[] __asm__("kDriNoStorage.driving_option_items");

void DrivingOptions::openHandling(int player) {
    OptionIndicator *&racingOff = player != 2 ? first.racingOff : second.racingOff;
    OptionIndicator *&racingOn = player != 2 ? first.racingOn : second.racingOn;
    OptionIndicator *&driftOff = player != 2 ? first.driftOff : second.driftOff;
    OptionIndicator *&driftOn = player != 2 ? first.driftOn : second.driftOn;
    const char *names[] = {
        player != 2 ? "racing_no" : "racing_no_2p",
        player != 2 ? "racing_yes" : "racing_yes_2p",
        player != 2 ? kDriNoName : "dri_no_2p",
        player != 2 ? "dri_yes" : "dri_yes_2p"
    };
    const void *resources = page.getResources();
    Object *parent = page.root();
    racingOff = reinterpret_cast<OptionIndicator *>(new Item(names[0], resources));
    reinterpret_cast<Item *>(racingOff)->attachTo(parent);
    racingOn = reinterpret_cast<OptionIndicator *>(new Item(names[1], resources));
    reinterpret_cast<Item *>(racingOn)->attachTo(parent);
    driftOff = reinterpret_cast<OptionIndicator *>(new Item(names[2], resources));
    reinterpret_cast<Item *>(driftOff)->attachTo(parent);
    driftOn = reinterpret_cast<OptionIndicator *>(new Item(names[3], resources));
    reinterpret_cast<Item *>(driftOn)->attachTo(parent);
    updateHandling(player);
}

void DrivingOptions::updateHandling(int player) {
    int selection = *(player != 2 ? &firstHandling : &secondHandling);
    OptionIndicator *&racingOff = player != 2 ? first.racingOff : second.racingOff;
    OptionIndicator *&racingOn = player != 2 ? first.racingOn : second.racingOn;
    OptionIndicator *&driftOff = player != 2 ? first.driftOff : second.driftOff;
    OptionIndicator *&driftOn = player != 2 ? first.driftOn : second.driftOn;
    if (selection == 0) {
        racingOn->visible = 1;
        racingOff->visible = 0;
        driftOn->visible = 0;
        driftOff->visible = 1;
    } else {
        racingOn->visible = 0;
        racingOff->visible = 1;
        driftOn->visible = 1;
        driftOff->visible = 0;
    }
}

extern const MemberFnSlot handlingUpdatesSlot __asm__("_9gt2k_menu$handlingUpdates");
const MemberFnSlot handlingUpdatesSlot __attribute__((aligned(8), section(".sdata"))) = {
    0, -1, slot_updateHandling
};

int PlayerPanels::handlingInput(int *result, int player) {
    PlayerSelection *selection = reinterpret_cast<PlayerSelection *>(this);
    int done;
    if (player != 2)
        done = handleInputNoRecolor(selection, player, result, &pad1, &first.handling,
                                    handlingUpdates[0], noRestrictions[0], 0, NullUpdate());
    else
        done = handleInputNoRecolor(selection, 2, result, &pad2, &second.handling,
                                    handlingUpdates[0], noRestrictions[0], 0, NullUpdate());
    return done;
}

void DrivingOptions::closeHandling(int player) {
    OptionIndicator **racingOff = player != 2 ? &first.racingOff : &second.racingOff;
    OptionIndicator **racingOn = player != 2 ? &first.racingOn : &second.racingOn;
    OptionIndicator **driftOff = player != 2 ? &first.driftOff : &second.driftOff;
    OptionIndicator **driftOn = player != 2 ? &first.driftOn : &second.driftOn;
    dismiss(racingOff);
    dismiss(racingOn);
    dismiss(driftOff);
    dismiss(driftOn);
}

int PlayerPanels::advance(int *step, int other, int *result, int player) {
    int done = 0;
    DrivingOptions *options = reinterpret_cast<DrivingOptions *>(this);
    ArcadeControl *arcade = reinterpret_cast<ArcadeControl *>(this);
    switch (*step) {
    case Cancel:
        *result = 0;
        done = 1;
        break;
    case OpenClass:
        openClass(player);
        ++*step;
    case Class:
        if (classInput(result, player)) {
            closeClass(player);
            if (!*result) *step = Cancel;
            else {
                ++*step;
                openCar(player);
            }
        }
        break;
    case OpenCar:
        openSpecifications(player);
        ++*step;
    case Car:
        if (carInput(result, player)) {
            closeSpecifications(player);
            if (!*result) {
                *step = OpenClass;
                closeCar(player);
            } else ++*step;
        }
        break;
    case OpenTransmission:
        options->openTransmission(player);
        ++*step;
    case Transmission:
        if (transmissionInput(result, player)) {
            options->closeTransmission(player);
            if (!*result) *step = OpenCar;
            else if (arcade->isCategoryTwo() || first.category.rawValue() == 5 || first.category.rawValue() == 6) *step = Ready;
            else ++*step;
        }
        break;
    case OpenHandling:
        options->openHandling(player);
        ++*step;
    case Handling:
        if (handlingInput(result, player)) {
            options->closeHandling(player);
            if (!*result) *step = OpenTransmission;
            else ++*step;
        }
        break;
    case Ready:
        if ((player != 2 ? &pad1 : &pad2)->cancel) {
            if (arcade->isCategoryTwo()) *step = OpenTransmission;
            else *step = OpenHandling;
            playMenuSe(1);
        } else if (other == Ready) ++*step;
        break;
    case Complete:
        closeCar(player);
        *result = 1;
        done = 1;
        break;
    }
    return done;
}

void PlayerPanels::closePage(int page, int player) {
    DrivingOptions *options = reinterpret_cast<DrivingOptions *>(this);
    switch (page) {
    case 1: case 3: case 5: case 7: case 10:
        break;
    case 2:
        closeClass(player);
        break;
    case 4:
        closeSpecifications(player);
        closeCar(player);
        break;
    case 6:
        options->closeTransmission(player);
        closeCar(player);
        break;
    case 8:
        options->closeHandling(player);
        closeCar(player);
        break;
    case 9:
        closeCar(player);
        break;
    }
}

int ArcadeControl::selectTwoCars(int result) {
    RecordsNavigation *page = reinterpret_cast<RecordsNavigation *>(prefix + 0x2e4);
    ScrollLoopControl *scroll = reinterpret_cast<ScrollLoopControl *>(this);
    PlayerPanels *players = reinterpret_cast<PlayerPanels *>(this);
    page->open("ar/select_car_2p", 0);
    page->enter(0);
    createAsyncLoadBuffer(0);
    playPageMovie(&g_mpegSurface, &modeMovie[CarPageMovie]);
    clearCarSlotFlags();
    scroll->animateScrollTarget();
    int firstStep, secondStep;
    secondStep = firstStep = PlayerPanels::OpenClass;
    setPageMode(10);
    int done;
    do {
        done = players->advance(&firstStep, secondStep, &result, 1);
        if (done) players->closePage(secondStep, 2);
        else {
            done = players->advance(&secondStep, firstStep, &result, 2);
            if (done) players->closePage(firstStep, 1);
        }
        reinterpret_cast<ControlBase *>(this)->onUpdate();
        if (players->expired) break;
    } while (!done);
    scroll->runScrollLoop();
    releaseAsyncLoadBuffer();
    page->finish();
    setPageMode(2);
    return result;
}

} // namespace gt2k_menu
