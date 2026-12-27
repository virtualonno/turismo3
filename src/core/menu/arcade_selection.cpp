#include "core/menu/operator_base.h"
#include "core/menu/operator_list.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#include "core/menu/transitive_ex.h"
#include "core/menu/smart_index_double_range.h"
#include "core/camera/menu_car_camera.h"
#include "core/garage/database_io.h"
#include "core/garage/equipment_records.h"
#include "core/garage/grouped_records.h"
#include "core/garage/record_data.h"
#include "core/garage/tuning_garage.h"
#include "core/menu/arcade_control.h"
#include "core/menu/arcade_item_owners.h"
#include "core/menu/arcade_labels.h"
#include "core/menu/car_model_object.h"
#include "core/menu/car_preview_color_manager.h"
#include "core/menu/circle_gauge.h"
#include "core/menu/driver_select_pages.h"
#include "core/menu/driving_options.h"
#include "core/menu/game_status_owner.h"
#include "core/menu/garage_wheel_model.h"
#include "core/menu/item_state.h"
#include "core/menu/menu_command.h"
#include "core/menu/menu_string.h"
#include "core/menu/mini_cursor.h"
#include "core/menu/mpeg_surface.h"
#include "core/menu/page_movies.h"
#include "core/menu/object.h"
#include "core/menu/page_layout.h"
#include "core/menu/page_manager.h"
#include "core/menu/page_resources.h"
#include "core/menu/player_panels.h"
#include "core/menu/records_menu_arg.h"
#include "core/menu/records_navigation.h"
#include "core/menu/scroll_arrows.h"
#include "core/menu/scroll_loop.h"
#include "core/menu/select_box.h"
#include "core/menu/selection_cursor_host.h"
#include "core/menu/selection_widgets.h"
#include "core/menu/smart_index.h"
#include "core/menu/smart_skip_index.h"
#include "core/menu/trial_color_panels.h"
#include "core/menu/trial_cross_bar.h"
#include "core/race/race_entry.h"
#include "core/race/race_units.h"
#include "core/race/show_room_car.h"
#include "core/system/pdistd_print_format.h"
#include "core/system/virtual_slot.h"
#include "gt3/edition.h"

const char *garageCarCellName(unsigned int car);
int savedGarageCarCount(unsigned int garage);
void *savedGarageCarAt(unsigned int status, int index);
void selectCarPreviewCode(void *mgr, const char *code);
void playMenuSe(int soundId);
void createAsyncLoadBuffer(int size);
void releaseAsyncLoadBuffer();
int formatTextBuffer(char *dst, const char *format, ...);
extern const char *equipmentCarRecordString232(const EquipmentStringTables *car);

extern "C" {
unsigned long carDatabaseKey(const char *name);
void constructCarEquipments(void *obj);
void destroyCarEquipments(void *equipments, int flags);
int startTransitiveScript(void *obj, const void *anim);
void resetTransitiveScript(void *obj);
void *createArcadeSpecLabel__FPvPCcPcf(void *owner, const char *name, void *parent, float size);
int setPageMode(int);
void playPageMovie(MpegSurface *, const void *);
void playArcadeCarPanelExit(void *);
void playArcadeCarPanelEnter(void *);
void slot_showLength() __asm__("showLength__Q29gt2k_menu17CarDimensionPanel");
void slot_showHeight() __asm__("showHeight__Q29gt2k_menu17CarDimensionPanel");
void slot_showWidth() __asm__("showWidth__Q29gt2k_menu17CarDimensionPanel");
void slot_showWheelBase() __asm__("showWheelBase__Q29gt2k_menu17CarDimensionPanel");
}

struct TransitiveObj;

struct ScopedEntryCarSpec {
    EntryCarSpec spec;
    ScopedEntryCarSpec() { constructCarEquipments(&spec); }
    ~ScopedEntryCarSpec() { destroyCarEquipments(&spec, 2); }
};

struct SpecLabelItem {
    unsigned char pad00[0x108];
    int mode;
};

struct ArcadeCarPanel {
#if !GT3_DUAL_MPEG_RPC
    unsigned char selection[0x3ac0];
#else
    unsigned char selection[0x3ae0];
#endif
    struct TransitiveObj *panel;
};

extern const gt2k_menu::MenuCommand g_dimensionFadeAnimData[5]
    __asm__("g_dimensionFadeAnim");
extern const gt2k_menu::MenuCommand g_dimensionMoveAnimData[3]
    __asm__("g_dimensionMoveAnim");

using gt2k_menu::MenuCommand;

extern const MenuCommand carPanelExitScript[2];
extern const MenuCommand carPanelEnterScript[2];

extern "C" {
extern const MenuCommand g_arcadeOverlayInAnim[3];
extern const MenuCommand g_arcadeOverlayOutAnim[3];
static const MenuCommand g_arcadeCarSpecAnim[4] __asm__("g_arcadeCarSpecAnim") __attribute__((aligned(16))) = {
    { MenuCommand::SetRect, { 0 }, 0, 0, { 0.0f }, 0 },
    { MenuCommand::Wait, { 0 }, 0, 0, { 0.25f }, 1 },
    { MenuCommand::MoveRect, { 0 }, 0, 0, { 16.0f, 0.0f, 0.0f, 0.0f, 2.0f }, 1 },
    { MenuCommand::Stop, { 0 }, 0, 0, { 0.0f }, 1 },
};
}

// The car shown for a player, as the equipment tables take it.
static inline EquipmentStringTables *previewEquipment(unsigned preview) {
    return reinterpret_cast<EquipmentStringTables *>(reinterpret_cast<CarPreviewColorManager *>(preview)->getActive());
}

namespace gt2k_menu {

extern MpegSurface g_mpegSurface;
extern const MenuCommand carPreviewScript[10];
extern const MenuCommand trialColorAnimation[3];

struct ArcadeHeaderOwner;
void showArcadeClassHeader(ArcadeHeaderOwner *owner);
void hideArcadeClassHeader(ArcadeHeaderOwner *owner);
void animateScroll(TransitiveObj *item);
void shiftScrollTarget(ScrollTarget *target, int page);
void jumpScrollTarget(ScrollTarget *target, int page);

Item *createTrialCarModel(SelectionWidgets *widgets, const char *code);
void initTrialColorBar(SelectionWidgets *widgets);
void updateTrialCarColor(SelectionWidgets *widgets, int player);

typedef void (ArcadeLabels::*CarFormatter)(char *, int, int);
extern const CarFormatter carMiniFormatters[];

class CarModelShadow : public Transitive {
public:
    unsigned char m_shadowPad[196 - sizeof(Transitive)];
    virtual ~CarModelShadow();
};

struct ModelHostView {
    unsigned char pad[0xcc];
    int depth;
};

#if !GT3_DUAL_MPEG_RPC
static const int kCarModelHostOffset = 0x3ab8;
static const int kCarModelSlotOffset = 0x3abc;
static const int kCarModelModeOffset = 0x3a0c;
static const int kCarModelShadowOffset = 0x3b1c;
#else
static const int kCarModelHostOffset = 0x3ad8;
static const int kCarModelSlotOffset = 0x3adc;
static const int kCarModelModeOffset = 0x3a2c;
static const int kCarModelShadowOffset = 0x3b3c;
#endif

struct TrialCarWidgetsView {
    unsigned char pad0000[0xdc8];
    int currentLayer;
    Object *layers[16];
    unsigned char pad0e0c[0xe40 - 0xe0c];
    int slotIndex;
    unsigned char pad0e44[0xe50 - 0xe44];
    unsigned char preview[0x3914 - 0xe50];
    int bodyColor;
    unsigned char pad3918[kCarModelModeOffset - 0x3918];
    int modelMode;
    unsigned char padMode[kCarModelHostOffset - (kCarModelModeOffset + 4)];
    Item *modelHost;
    Object *carModel;
    unsigned char padSlot[kCarModelShadowOffset - (kCarModelSlotOffset + 4)];
    CarModelShadow *modelShadow;
};

struct CarDimensions {
    char prefix[26];
    short length;
    short reserved[2];
    short width;
    short height;
    short wheelBase;
};

class CarDimensionPanel {
    char widget[196];
    const CarDimensions *dimensions;

    void addLabel(const char *text);
public:
    void showLength();
    void showWidth();
    void showHeight();
    void showWheelBase();
};

struct CarSelectionSettings {
    char options[0x5ec];
    int car;
};

static inline CarSelectionSettings *carSettings() {
    return reinterpret_cast<CarSelectionSettings *>(getSession());
}

bool ArcadeControl::usesStandardClass(int player) const {
    int selection = *(player != 2 ? &firstClass : &secondClass);
    // Home garage, guest garage and preview are not standard class selections.
    bool standard = false;
    if (selection != 5)
        if (selection != 6)
            standard = selection != 8;
    return standard;
}

int ArcadeControl::carCount(int player) {
    int selection = *(player != 2 ? &firstClass : &secondClass);
    switch (selection) {
    case 0: case 1: case 2: case 3: case 4: case 7: case 8: {
        const GroupedRecords *records = reinterpret_cast<const GroupedRecords *>(getCourseDatabase());
        return records->wideCount(reinterpret_cast<int>(playerClassName(player)));
    }
    case 5:
        return savedGarageCarCount(reinterpret_cast<unsigned int>(gt2k_game::getGameStatus()));
    case 6:
        return savedGarageCarCount(reinterpret_cast<unsigned int>(gt2k_game::getGameStatusOwner()->get()));
    }
    return -1;
}

const char *ArcadeLabels::carKey(int player, int index) {
    int &selection = player != 2 ? firstClass : secondClass;
    int *car = player != 2 ? &firstCar : &secondCar;
    if (index < 0)
        index = *car;
    switch (selection) {
    case 0: case 1: case 2: case 3: case 4: case 7: case 8: {
        const GroupedRecords *records = reinterpret_cast<const GroupedRecords *>(getCourseDatabase());
        int key = records->wideKey(index, reinterpret_cast<int>(playerClassName(player)));
        return reinterpret_cast<const char *>(key);
    }
    case 5: {
        unsigned int status = reinterpret_cast<unsigned int>(gt2k_game::getGameStatus());
        return garageCarCellName(reinterpret_cast<unsigned int>(savedGarageCarAt(status, index)));
    }
    case 6: {
        unsigned int status = reinterpret_cast<unsigned int>(gt2k_game::getGameStatusOwner()->get());
        return garageCarCellName(reinterpret_cast<unsigned int>(savedGarageCarAt(status, index)));
    }
    }
    return 0;
}

void ArcadePreviewOwner::applyPreviewCar(int player) {
    int *classPtr = (player != 2) ? &classIndex0 : &classIndex1;
    int *carIdPtr = (player != 2) ? &carId0 : &carId1;
    CarPreviewColorManager *p0 = &preview0;
    CarPreviewColorManager *p1 = &preview1;
    CarPreviewColorManager *preview = (player == 2) ? p1 : p0;
    int carId = *carIdPtr;

    switch (*classPtr) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 7:
    case 8: {
        CourseDatabase *db = getCourseDatabase();
        const char *name = reinterpret_cast<const ArcadeControl *>(this)->playerClassName(player);
        selectCarPreviewCode(
            preview,
            reinterpret_cast<const char *>(reinterpret_cast<const GroupedRecords *>(db)->wideKey(
                carId, reinterpret_cast<int>(name))));
        break;
    }
    case 5: {
        void *entry = savedGarageCarAt(reinterpret_cast<unsigned int>(gt2k_game::getGameStatus()), carId);
        preview->setEquipment(
            reinterpret_cast<const CarEquipmentState *>(reinterpret_cast<unsigned char *>(entry) +
                                                        0x10));
        break;
    }
    case 6: {
        void *entry = savedGarageCarAt(
            reinterpret_cast<unsigned int>(gt2k_game::getGameStatusOwner()->get()), carId);
        preview->setEquipment(
            reinterpret_cast<const CarEquipmentState *>(reinterpret_cast<unsigned char *>(entry) +
                                                        0x10));
        break;
    }
    default:
        break;
    }
}

const char *ArcadeLabels::carResource(const char *key) {
    ScopedEntryCarSpec scoped;
    if (scoped.spec.setCarId(carDatabaseKey(key))) {
        return equipmentCarRecordString232(reinterpret_cast<const EquipmentStringTables *>(&scoped.spec));
    }
    return "";
}

int ArcadeControl::carRestricted(int index, int player) {
    int *selection = player == 2 ? &secondClass : &firstClass;
    int restricted = isCategoryTwo();
    if (*selection == 5) {
        if (restricted) {
            unsigned int status = reinterpret_cast<unsigned int>(gt2k_game::getGameStatus());
            TuningGarage *garage = static_cast<TuningGarage *>(savedGarageCarAt(status, index));
            return !garage->ownedParts.test(66);
        }
    } else if (*selection == 6) {
        if (restricted) {
            unsigned int status = reinterpret_cast<unsigned int>(gt2k_game::getGameStatusOwner()->get());
            TuningGarage *garage = static_cast<TuningGarage *>(savedGarageCarAt(status, index));
            return !garage->ownedParts.test(66);
        }
    } else {
        const GroupedRecords *records = reinterpret_cast<const GroupedRecords *>(getCourseDatabase());
        return records->wideEnabled(index, reinterpret_cast<int>(playerClassName(player))) ^ 1;
    }
    return 0;
}

void *ArcadeControl::garageCar(int player) {
    int selection = *(player != 2 ? &firstClass : &secondClass);
    int index = *(player != 2 ? &firstCar : &secondCar);
    switch (selection) {
    case 0: case 1: case 2: case 3: case 4: case 7: case 8:
        return 0;
    case 5:
        return savedGarageCarAt(reinterpret_cast<unsigned int>(gt2k_game::getGameStatus()), index);
    case 6:
        return savedGarageCarAt(reinterpret_cast<unsigned int>(gt2k_game::getGameStatusOwner()->get()), index);
    }
    return 0;
}

void ArcadeControl::configureColors(void *preview, int selection, int *color) {
    SmartIndexT<int> *index = reinterpret_cast<SmartIndexT<int> *>(color);
    if (selection == 5 || selection == 6) {
        int current = static_cast<CarPreviewColorManager *>(preview)->getActive()->colorIndex;
        index->setRange(current, current + 1);
        index->setValue(current);
    } else {
        int count = static_cast<CarPreviewColorManager *>(preview)->getColorList();
        if (!count)
            index->setRange(0, 1);
        else
            index->setRange(0, count);
        index->setValue(0);
    }
}

void ArcadeControl::configurePlayerColors(int player) {
    if (player != 2)
        configureColors(firstPreview, firstClass, &firstColor);
    else
        configureColors(secondPreview, secondClass, &secondColor);
}

void SelectionWidgets::positionCarPanel(unsigned int page) {
    if (page == 0)
        carPanel->y = carPanelY;
    else
        carPanel->y = carPanelY - pageOffset(page) - 448.0f * 0.3f;
}

void PlayerPanels::refreshColor() {
    setCarBodyColor(firstModel, first.color.rawValue());
    animateScroll(reinterpret_cast<TransitiveObj *>(colorName));
    updateColorName();
}

Item *createTrialCarModel(SelectionWidgets *widgets, const char *code) {
    TrialCarWidgetsView *view = reinterpret_cast<TrialCarWidgetsView *>(widgets);
    CarModelObject *model = new CarModelObject(
        reinterpret_cast<ModelHostView *>(view->modelHost)->depth,
        view->preview,
        0,
        view->slotIndex);
    model->setPreviewKey(code);
    setCarBodyColor(model, view->bodyColor);
    void *entry = reinterpret_cast<ArcadeControl *>(widgets)->garageCar(0);
    if (entry) {
        reinterpret_cast<GarageWheelModel *>(model)->setWheelName(
            carEntrySetting(reinterpret_cast<GarageEntryView *>(entry)));
    }
    Item *host = view->modelHost;
    model->setPriority(host->priority());
    if (view->modelMode == 1) {
        model->mode = 3;
    } else {
        model->mode = 0;
    }
    return reinterpret_cast<Item *>(model);
}

Item *ArcadeColorChipOwner::createColorChipItem(int player) {
    unsigned int box[64];
    void *c1 = color1;
    void *c2 = color2;
    SmartIndexT<int> *colors = reinterpret_cast<SmartIndexT<int> *>((player != 2) ? c1 : c2);
    CarPreviewColorManager *p1 = &preview1;
    CarPreviewColorManager *p2 = &preview2;
    CarPreviewColorManager *preview = (player == 2) ? p2 : p1;
    const char *name = (player != 2) ? "color_chip" : "color_chip_2p";
    void *arg = parent;
    preview->setColorBox(box, 0);
    SelectBox *selectBox = new SelectBox(name, colors, box, arg);
    return selectBox;
}

Item *ArcadeDriveLayoutOwner::createDriveLayoutItem(int player) {
    const void *a = arg;
    int layout;
    if (player != 2) {
        layout = (int)reinterpret_cast<ShowRoomCar *>(&car1)->driveLayout();
    } else {
        layout = (int)reinterpret_cast<ShowRoomCar *>(&car2)->driveLayout();
    }
    const char *name;
    switch (layout) {
    case 18002:
        name = "fr";
        break;
    case 17990:
        name = "ff";
        break;
    case 0x345744:
        name = "four_wd";
        break;
    case 19794:
        name = "mr";
        break;
    case 21074:
        name = "rr";
        break;
    default:
        name = "fr";
        break;
    }
    if (player != 2) {
        Item *item = new Item(name, a);
        return item;
    }
    char buf[32];
    pdistd::sprintf(buf, "%s_2p", name);
    Item *item = new Item(buf, a);
    return item;
}

} // namespace gt2k_menu

// Japan shows the engine record in ps; export builds use the selected power unit.
gt2k_menu::Item *ArcadeSpecOwner::createPowerLabel(int player) {
    char text[32];
    unsigned preview = reinterpret_cast<unsigned>(player == 2 ? secondPreview : firstPreview);
    void *resources = parent;
    SpecLabelItem *item = static_cast<SpecLabelItem *>(
        createArcadeSpecLabel__FPvPCcPcf(this, player != 2 ? "ps" : "ps_2p", resources, 24.0f));
    item->mode = 12;
#if !GT3_CONVERTED_UNITS
    int power = partRecord6(previewEquipment(preview))->power;
#else
    int power = entryEnginePower(previewEquipment(preview));
#endif
    if (power) {
#if !GT3_CONVERTED_UNITS
        const EquipmentStringTables *equipment = previewEquipment(preview);
        const EngineRecord *engine = partRecord6(equipment);
        const char *rpm = stringsTableEntryAt(equipment->descriptions, engine->powerRpmLabel);
        pdistd::sprintf(text, "%dps/%s", power, rpm);
#else
        const char *rpm = enginePowerRpmLabel(previewEquipment(preview));
        const char *unit = raceUnits.powerLabel();
        pdistd::sprintf(text, "%d%s/%s", power, unit, rpm);
#endif
    } else
        pdistd::sprintf(text, "----");
    reinterpret_cast<gt2k_menu::String *>(item)->setText(text);
    startTransitiveScript(item, g_arcadeCarSpecAnim);
    return reinterpret_cast<gt2k_menu::Item *>(item);
}

// Japan shows the engine record in kgm; export builds use the selected torque unit.
gt2k_menu::Item *ArcadeSpecOwner::createTorqueLabel(int player) {
    char text[32];
    unsigned preview = reinterpret_cast<unsigned>(player == 2 ? secondPreview : firstPreview);
    void *resources = parent;
    SpecLabelItem *item = static_cast<SpecLabelItem *>(
        createArcadeSpecLabel__FPvPCcPcf(this, player != 2 ? "kgm" : "kgm_2p", resources, 24.0f));
    item->mode = 12;
#if !GT3_CONVERTED_UNITS
    int torque = partRecord6(previewEquipment(preview))->torque;
#else
    int torque = entryEngineTorque(previewEquipment(preview));
#endif
    if (torque) {
#if !GT3_CONVERTED_UNITS
        const EquipmentStringTables *equipment = previewEquipment(preview);
        const EngineRecord *engine = partRecord6(equipment);
        const char *rpm = stringsTableEntryAt(equipment->descriptions, engine->torqueRpmLabel);
        formatTextBuffer(text, "%.2tkgm/%s", torque, rpm);
#else
        const char *rpm = engineTorqueRpmLabel(previewEquipment(preview));
        formatTextBuffer(text, "%.2t%s/%s", torque, raceUnits.torqueLabel(), rpm);
#endif
    } else
        pdistd::sprintf(text, "----");
    reinterpret_cast<gt2k_menu::String *>(item)->setText(text);
    startTransitiveScript(item, g_arcadeCarSpecAnim);
    return reinterpret_cast<gt2k_menu::Item *>(item);
}

gt2k_menu::Item *ArcadeSpecOwner::createDrivetrainSpecItem(const char *name) {
    SpecLabelItem *item = static_cast<SpecLabelItem *>(
        createArcadeSpecLabel__FPvPCcPcf(this, name, parent, 24.0f));
    item->mode = 12;
    startTransitiveScript(item, g_arcadeCarSpecAnim);
    return reinterpret_cast<gt2k_menu::Item *>(item);
}

namespace gt2k_menu {

void PlayerPanels::updateColorName() {
    const void *arg = page.getResources();
    Object *parent = page.root();
    colorName = new Item("color_name", arg);
    const char *name = firstPreview.getColorName(first.color.rawValue());
    if (name != 0 && name[0] == '-') {
        name = 0;
    }
    colorName->setText(name);
    reinterpret_cast<ScrollArrows *>(this)->attach(*reinterpret_cast<ScrollMotion *>(colorName), colorNameTarget);
    reinterpret_cast<Object *>(colorName)->attachTo(parent);
}

} // namespace gt2k_menu

const gt2k_menu::MenuCommand g_dimensionFadeAnimData[5] __attribute__((aligned(8))) = {
    { gt2k_menu::MenuCommand::SetColor, { 0 }, 0, 0, { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f }, 0 },
    { gt2k_menu::MenuCommand::FadeColor, { 0 }, 0, 0, { 0.0f, 0.0f, 0.0f, 1.0f, 0.5f, 0.0f, 0.0f }, 1 },
    { gt2k_menu::MenuCommand::Wait, { 0 }, 0, 0, { 3.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f }, 1 },
    { gt2k_menu::MenuCommand::FadeColor, { 0 }, 0, 0, { 0.0f, 0.0f, 0.0f, -1.0f, 0.5f, 0.0f, 0.0f }, 1 },
    { gt2k_menu::MenuCommand::Kill, { 0 }, 0, 0, { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f }, 1 },
};

const gt2k_menu::MenuCommand g_dimensionMoveAnimData[3] __attribute__((aligned(8))) = {
    { gt2k_menu::MenuCommand::SetBounds, { 0 }, 0, 0, { 100.0f, 250.0f, 21.0f, 17.0f, 0.0f, 0.0f, 0.0f }, 0 },
    { gt2k_menu::MenuCommand::Move, { 0 }, 0, 0, { 0.0f, -40.0f, 8.0f, 0.0f, 0.0f, 0.0f, 0.0f }, 1 },
    { gt2k_menu::MenuCommand::Stop, { 0 }, 0, 0, { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f }, 1 },
};

namespace gt2k_menu {

void CarDimensionPanel::addLabel(const char *text) {
    String *label = new String(text, "sw_20#1");
    startTransitiveScript(label, g_dimensionFadeAnimData);
    startTransitiveScript(label, g_dimensionMoveAnimData);
    reinterpret_cast<float *>(label)[6] = 4.0f;
    label->attachTo(reinterpret_cast<Object *>(this));
}

void CarDimensionPanel::showLength() {
    static const char kDimLengthFmt[16] = "Length\n%dmm";
    char text[32];
    pdistd::sprintf(text, kDimLengthFmt, dimensions->length);
    addLabel(text);
}

void CarDimensionPanel::showWidth() {
    static const char kDimWidthFmt[16] = "Width\n%dmm";
    char text[32];
    pdistd::sprintf(text, kDimWidthFmt, dimensions->width);
    addLabel(text);
}

void CarDimensionPanel::showHeight() {
    static const char kDimHeightFmt[16] = "Height\n%dmm";
    char text[32];
    pdistd::sprintf(text, kDimHeightFmt, dimensions->height);
    addLabel(text);
}

void CarDimensionPanel::showWheelBase() {
    static const char kDimWheelBaseFmt[16] = "WheelBase\n%dmm";
    char text[32];
    pdistd::sprintf(text, kDimWheelBaseFmt, dimensions->wheelBase);
    addLabel(text);
}

const MenuCommand carPreviewScript[10] __attribute__((aligned(8))) = {
    { MenuCommand::Wait, { 0 }, 0, 0, { 1.0f }, 1 },
    { MenuCommand::Callback, { reinterpret_cast<int>(slot_showLength) }, 0, 0, { 0.0f }, 0 },
    { MenuCommand::Wait, { 0 }, 0, 0, { 1.0f }, 1 },
    { MenuCommand::Callback, { reinterpret_cast<int>(slot_showHeight) }, 0, 0, { 0.0f }, 0 },
    { MenuCommand::Wait, { 0 }, 0, 0, { 1.0f }, 1 },
    { MenuCommand::Callback, { reinterpret_cast<int>(slot_showWidth) }, 0, 0, { 0.0f }, 0 },
    { MenuCommand::Wait, { 0 }, 0, 0, { 1.0f }, 1 },
    { MenuCommand::Callback, { reinterpret_cast<int>(slot_showWheelBase) }, 0, 0, { 0.0f }, 0 },
    { MenuCommand::Wait, { 0 }, 0, 0, { 0.5f }, 1 },
    { MenuCommand::Restart, { 0 }, 0, 0, { 0.0f }, 0 },
};

char kPreviewColorSelection[16] __attribute__((section(".rodata"), aligned(8))) = "color_selection";
char kPreviewHandling[16] __attribute__((section(".rodata"), aligned(8))) = "handling";
char kPreviewAcceleration[16] __attribute__((section(".rodata"), aligned(8))) = "acceleration";
char kPreviewHandlingGauge[16] __attribute__((section(".rodata"), aligned(8))) = "handling_gauge";
char kPreviewSpeedGauge[16] __attribute__((section(".rodata"), aligned(8))) = "speed_gauge";
char kPreviewAccelerationGauge[24] __attribute__((section(".rodata"), aligned(8))) = "acceleration_gauge";

void DriverPage::createPreviewEffect() {
    Object *parent = page.getRoot();
    previewEffect = new TransitiveEX(reinterpret_cast<ShowRoomCar *>(preview));
    startTransitiveScript(reinterpret_cast<TransitiveObj *>(previewEffect), carPreviewScript);
    previewEffect->attachTo(parent);
}

void ArcadeLabels::formatCarMini(char *out, int index, int player) {
    const char *key = carKey(player, index);
    const char *resource = carResource(key);
    pdistd::sprintf(out, "%s_mini", resource);
}

void DriverPage::refreshCar() {
    ArcadeLabels *labels = reinterpret_cast<ArcadeLabels *>(this);
    SelectionWidgets *widgets = reinterpret_cast<SelectionWidgets *>(this);
    const char *key = labels->carKey(0, -1);
    PageResources *resources = page.getResources();
    Object *parent = page.getRoot();
    reinterpret_cast<ArcadePreviewOwner *>(this)->applyPreviewCar(0);
    labels->configurePlayerColors(0);
    color.setValue(0);
    reinterpret_cast<PlayerPanels *>(this)->refreshColor();
    model->markDead();
    model = createTrialCarModel(widgets, key);
    model->attachTo(parent);
    shiftScrollTarget(reinterpret_cast<ScrollTarget *>(bar), car.rawValue());
    widgets->update(reinterpret_cast<ScrollRange &>(car));
    animateScroll(reinterpret_cast<TransitiveObj *>(logo));
    const char *name = labels->carResource(key);
    logo = new Item(name, resources);
    widgets->attach(*reinterpret_cast<ScrollMotion *>(logo), reinterpret_cast<ScrollTarget *>(bar));
    logo->attachTo(parent);
    animateScroll(reinterpret_cast<TransitiveObj *>(colorSelection));
    colorSelection = new Item(kPreviewColorSelection, resources);
    widgets->attach(*reinterpret_cast<ScrollMotion *>(colorSelection), reinterpret_cast<ScrollTarget *>(bar));
    colorSelection->attachTo(parent);
    animateScroll(reinterpret_cast<TransitiveObj *>(chip));
    static_cast<SelectBox *>(chip)->m_locked = 1;
    chip = reinterpret_cast<ArcadeColorChipOwner *>(this)->createColorChipItem(0);
    widgets->attach(*reinterpret_cast<ScrollMotion *>(chip), reinterpret_cast<ScrollTarget *>(bar));
    chip->attachTo(parent);
    animateScroll(reinterpret_cast<TransitiveObj *>(drive));
    drive = reinterpret_cast<ArcadeDriveLayoutOwner *>(this)->createDriveLayoutItem(0);
    widgets->attach(*reinterpret_cast<ScrollMotion *>(drive), reinterpret_cast<ScrollTarget *>(bar));
    drive->attachTo(parent);
    animateScroll(reinterpret_cast<TransitiveObj *>(colorName));
    reinterpret_cast<PlayerPanels *>(this)->updateColorName();
    ArcadeSpecOwner *spec = reinterpret_cast<ArcadeSpecOwner *>(this);
    animateScroll(reinterpret_cast<TransitiveObj *>(power));
    power = spec->createPowerLabel(0);
    widgets->attach(*reinterpret_cast<ScrollMotion *>(power), reinterpret_cast<ScrollTarget *>(bar));
    power->attachTo(parent);
    animateScroll(reinterpret_cast<TransitiveObj *>(torque));
    torque = spec->createTorqueLabel(0);
    widgets->attach(*reinterpret_cast<ScrollMotion *>(torque), reinterpret_cast<ScrollTarget *>(bar));
    torque->attachTo(parent);
    animateScroll(reinterpret_cast<TransitiveObj *>(handling));
    handling = spec->createDrivetrainSpecItem(kPreviewHandling);
    widgets->attach(*reinterpret_cast<ScrollMotion *>(handling), reinterpret_cast<ScrollTarget *>(bar));
    handling->attachTo(parent);
    animateScroll(reinterpret_cast<TransitiveObj *>(speed));
    speed = spec->createDrivetrainSpecItem("speed");
    widgets->attach(*reinterpret_cast<ScrollMotion *>(speed), reinterpret_cast<ScrollTarget *>(bar));
    speed->attachTo(parent);
    animateScroll(reinterpret_cast<TransitiveObj *>(acceleration));
    acceleration = spec->createDrivetrainSpecItem(kPreviewAcceleration);
    widgets->attach(*reinterpret_cast<ScrollMotion *>(acceleration), reinterpret_cast<ScrollTarget *>(bar));
    acceleration->attachTo(parent);
    animateScroll(reinterpret_cast<TransitiveObj *>(handlingGauge));
    handlingGauge = new CircleGauge(reinterpret_cast<ShowRoomCar *>(preview), kPreviewHandlingGauge, resources, 0);
    widgets->attach(*reinterpret_cast<ScrollMotion *>(handlingGauge), reinterpret_cast<ScrollTarget *>(bar));
    handlingGauge->attachTo(parent);
    animateScroll(reinterpret_cast<TransitiveObj *>(speedGauge));
    speedGauge = new CircleGauge(reinterpret_cast<ShowRoomCar *>(preview), kPreviewSpeedGauge, resources, 1);
    widgets->attach(*reinterpret_cast<ScrollMotion *>(speedGauge), reinterpret_cast<ScrollTarget *>(bar));
    speedGauge->attachTo(parent);
    animateScroll(reinterpret_cast<TransitiveObj *>(accelerationGauge));
    accelerationGauge = new CircleGauge(reinterpret_cast<ShowRoomCar *>(preview), kPreviewAccelerationGauge, resources, 2);
    widgets->attach(*reinterpret_cast<ScrollMotion *>(accelerationGauge), reinterpret_cast<ScrollTarget *>(bar));
    accelerationGauge->attachTo(parent);
    previewEffect->markDead();
    createPreviewEffect();
    updateTrialCarColor(widgets, 0);
}

const MenuCommand trialColorAnimation[3] __attribute__((aligned(8))) = {
    { MenuCommand::SetColor, { 0 }, 0, 0, { 1.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f }, 0 },
    { MenuCommand::FadeColor, { 0 }, 0, 0, { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f }, 1 },
    { MenuCommand::Stop, { 0 }, 0, 0, { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f }, 1 },
};

void updateTrialCarColor(SelectionWidgets *widgets, int player) {
    TrialColorPanels *panels = reinterpret_cast<TrialColorPanels *>(widgets);
    startTransitiveScript(player != 2 ? panels->first : panels->second, trialColorAnimation);
}

void DrivingOptions::updateTransmission() {
    if (firstTransmission == 0) {
        first.autoOn->visible = 1;
        first.autoOff->visible = 0;
        first.manualOn->visible = 0;
        first.manualOff->visible = 1;
    } else {
        first.autoOn->visible = 0;
        first.autoOff->visible = 1;
        first.manualOn->visible = 1;
        first.manualOff->visible = 0;
    }
}

void DrivingOptions::updateHandling() {
    if (firstHandling == 0) {
        first.racingOn->visible = 1;
        first.racingOff->visible = 0;
        first.driftOn->visible = 0;
        first.driftOff->visible = 1;
    } else {
        first.racingOn->visible = 0;
        first.racingOff->visible = 1;
        first.driftOn->visible = 1;
        first.driftOff->visible = 0;
    }
}

static char kArcadeCarStorage[8] __asm__("kArcadeCarStorage.arcade_selection") __attribute__((aligned(8), section(".sdata"))) = "car";
extern const char kArcadeCarName[] __asm__("kArcadeCarStorage.arcade_selection");
const CarFormatter carMiniFormatters[] = { &ArcadeLabels::formatCarMini };

void DriverPage::createCars() {
    static char kTrialCrossBar[16] __attribute__((section(".rodata"), aligned(8))) = "cross_bar";
    static char kTrialMiniCars[16] __attribute__((section(".rodata"), aligned(8))) = "mini_cars";
    static char kTrialAutoYes[16] __attribute__((section(".rodata"), aligned(8))) = "auto_yes";
    static char kTrialManuYes[16] __attribute__((section(".rodata"), aligned(8))) = "manu_yes";
    static char kTrialRacingNo[16] __attribute__((section(".rodata"), aligned(8))) = "racing_no";
    static char kTrialRacingYes[16] __attribute__((section(".rodata"), aligned(8))) = "racing_yes";
    ArcadeLabels *labels = reinterpret_cast<ArcadeLabels *>(this);
    SelectionWidgets *widgets = reinterpret_cast<SelectionWidgets *>(this);
    TimeTrialDocOwner *docs = reinterpret_cast<TimeTrialDocOwner *>(this);
    const char *key = labels->carKey(0, -1);
    reinterpret_cast<ArcadePreviewOwner *>(this)->applyPreviewCar(0);
    PageResources *resources = page.getResources();
    Object *parent = page.getRoot();
    labels->configurePlayerColors(0);
    // Anchor the cross-bar carousel, 3D preview car, and mini-car cursor strip.
    bar = new TrialCrossBar(0);
    reinterpret_cast<ItemState *>(bar)->setResourceByName(kTrialCrossBar, resources);
    bar->m_originX = bar->m_posX.getPosition();
    bar->m_originY = bar->m_posY.getPosition();
    panelY = bar->m_posY.getPosition();
    bar->attachTo(parent);
    jumpScrollTarget(reinterpret_cast<ScrollTarget *>(bar), car.rawValue());

    host = new Item(kArcadeCarName, resources);
    host->m_visible = 0;
    host->attachTo(parent);
    model = createTrialCarModel(widgets, key);
    model->attachTo(parent);
    docs->createArrowPair(reinterpret_cast<ScrollRange &>(car), resources, parent);

    const char *name = labels->carResource(key);
    logo = new Item(name, resources);
    widgets->attach(*reinterpret_cast<ScrollMotion *>(logo), reinterpret_cast<ScrollTarget *>(bar));
    logo->attachTo(parent);
    cursor = createTrialMiniCursor(reinterpret_cast<SelectionCursorHost *>(this), kTrialMiniCars, car,
                                   reinterpret_cast<const MiniFormatter &>(carMiniFormatters[0]), 0);
    reinterpret_cast<ItemSlotOwner *>(cursor)->setItemB("x", resources);
    for (int i = 0; i < car.getRange(); ++i) {
        if (labels->carRestricted(i, 0)) cursor->setSlotValue(i, 1);
    }
    widgets->attach(*reinterpret_cast<ScrollMotion *>(cursor), reinterpret_cast<ScrollTarget *>(bar));
    cursor->attachTo(parent);
    // Build color chip, drivetrain badge, power/torque readouts, and stat gauges.
    colorSelection = new Item(kPreviewColorSelection, resources);
    widgets->attach(*reinterpret_cast<ScrollMotion *>(colorSelection), reinterpret_cast<ScrollTarget *>(bar));
    colorSelection->attachTo(parent);
    chip = reinterpret_cast<ArcadeColorChipOwner *>(this)->createColorChipItem(0);
    widgets->attach(*reinterpret_cast<ScrollMotion *>(chip), reinterpret_cast<ScrollTarget *>(bar));
    chip->attachTo(parent);
    drive = reinterpret_cast<ArcadeDriveLayoutOwner *>(this)->createDriveLayoutItem(0);
    widgets->attach(*reinterpret_cast<ScrollMotion *>(drive), reinterpret_cast<ScrollTarget *>(bar));
    drive->attachTo(parent);
    reinterpret_cast<PlayerPanels *>(this)->updateColorName();
    colorName->m_active = 0;
    ArcadeSpecOwner *spec = reinterpret_cast<ArcadeSpecOwner *>(this);
    power = spec->createPowerLabel(0);
    widgets->attach(*reinterpret_cast<ScrollMotion *>(power), reinterpret_cast<ScrollTarget *>(bar));
    power->attachTo(parent);
    torque = spec->createTorqueLabel(0);
    widgets->attach(*reinterpret_cast<ScrollMotion *>(torque), reinterpret_cast<ScrollTarget *>(bar));
    torque->attachTo(parent);
    handling = spec->createDrivetrainSpecItem(kPreviewHandling);
    widgets->attach(*reinterpret_cast<ScrollMotion *>(handling), reinterpret_cast<ScrollTarget *>(bar));
    handling->attachTo(parent);
    speed = spec->createDrivetrainSpecItem("speed");
    widgets->attach(*reinterpret_cast<ScrollMotion *>(speed), reinterpret_cast<ScrollTarget *>(bar));
    speed->attachTo(parent);
    acceleration = spec->createDrivetrainSpecItem(kPreviewAcceleration);
    widgets->attach(*reinterpret_cast<ScrollMotion *>(acceleration), reinterpret_cast<ScrollTarget *>(bar));
    acceleration->attachTo(parent);
    handlingGauge = new CircleGauge(reinterpret_cast<ShowRoomCar *>(preview), kPreviewHandlingGauge, resources, 0);
    widgets->attach(*reinterpret_cast<ScrollMotion *>(handlingGauge), reinterpret_cast<ScrollTarget *>(bar));
    handlingGauge->attachTo(parent);
    speedGauge = new CircleGauge(reinterpret_cast<ShowRoomCar *>(preview), kPreviewSpeedGauge, resources, 1);
    widgets->attach(*reinterpret_cast<ScrollMotion *>(speedGauge), reinterpret_cast<ScrollTarget *>(bar));
    speedGauge->attachTo(parent);
    accelerationGauge = new CircleGauge(reinterpret_cast<ShowRoomCar *>(preview), kPreviewAccelerationGauge, resources, 2);
    widgets->attach(*reinterpret_cast<ScrollMotion *>(accelerationGauge), reinterpret_cast<ScrollTarget *>(bar));
    accelerationGauge->attachTo(parent);
    createPreviewEffect();
    initTrialColorBar(widgets);

    // Create transmission (AT/MT) and handling (racing/drift) toggles on rows 1 and 2.
    autoOff = new Item("auto_no", resources);
    autoOff->m_posX.setPosition(220.0f);
    autoOff->m_posY.setPosition(pageOffset(1));
    autoOff->m_anchor = bar;
    autoOff->m_anchorAxes = 2;
    autoOff->attachTo(parent);
    autoOn = new Item(kTrialAutoYes, resources);
    autoOn->m_posX.setPosition(220.0f);
    autoOn->m_posY.setPosition(pageOffset(1));
    autoOn->m_anchor = bar;
    autoOn->m_anchorAxes = 2;
    autoOn->attachTo(parent);
    manualOff = new Item("manu_no", resources);
    manualOff->m_posX.setPosition(420.0f);
    manualOff->m_posY.setPosition(pageOffset(1));
    manualOff->m_anchor = bar;
    manualOff->m_anchorAxes = 2;
    manualOff->attachTo(parent);
    manualOn = new Item(kTrialManuYes, resources);
    manualOn->m_posX.setPosition(420.0f);
    manualOn->m_posY.setPosition(pageOffset(1));
    manualOn->m_anchor = bar;
    manualOn->m_anchorAxes = 2;
    manualOn->attachTo(parent);
    reinterpret_cast<DrivingOptions *>(this)->updateTransmission();

    racingOff = new Item(kTrialRacingNo, resources);
    racingOff->m_posX.setPosition(220.0f);
    racingOff->m_posY.setPosition(pageOffset(2));
    racingOff->m_anchor = bar;
    racingOff->m_anchorAxes = 2;
    racingOff->attachTo(parent);
    racingOn = new Item(kTrialRacingYes, resources);
    racingOn->m_posX.setPosition(220.0f);
    racingOn->m_posY.setPosition(pageOffset(2));
    racingOn->m_anchor = bar;
    racingOn->m_anchorAxes = 2;
    racingOn->attachTo(parent);
    driftOff = new Item("dri_no", resources);
    driftOff->m_posX.setPosition(420.0f);
    driftOff->m_posY.setPosition(pageOffset(2));
    driftOff->m_anchor = bar;
    driftOff->m_anchorAxes = 2;
    driftOff->attachTo(parent);
    driftOn = new Item("dri_yes", resources);
    driftOn->m_posX.setPosition(420.0f);
    driftOn->m_posY.setPosition(pageOffset(2));
    driftOn->m_anchor = bar;
    driftOn->m_anchorAxes = 2;
    driftOn->attachTo(parent);
    reinterpret_cast<DrivingOptions *>(this)->updateHandling();
}

void SelectionWidgets::clearCars() {
    carPanel = 0;
    carPanels[0] = 0;
    carPanels[1] = 0;
    carPanels[2] = 0;
    clear();
    controls[1] = 0;
    specifications[0] = 0;
    specifications[1] = 0;
    specifications[2] = 0;
    specifications[3] = 0;
    specifications[4] = 0;
    specifications[5] = 0;
    specifications[6] = 0;
    specifications[7] = 0;
    specifications[8] = 0;
    specifications[9] = 0;
    specifications[10] = 0;
    specifications[11] = 0;
    specifications[12] = 0;
    colorSelection = 0;
    indicators.autoOff = 0;
    indicators.autoOn = 0;
    indicators.manualOff = 0;
    indicators.manualOn = 0;
    indicators.racingOff = 0;
    indicators.racingOn = 0;
    indicators.driftOff = 0;
    indicators.driftOn = 0;
}

} // namespace gt2k_menu

// The panel of the chosen car fades out for the transmission page, and back in on a cancel.
const MenuCommand carPanelExitScript[2] = {
    { MenuCommand::Fade, { 0 }, 0, 0, { -2.0f, 0.5f }, 1 },
    { MenuCommand::Stop, { 0 }, 0, 0, { 0.0f }, 1 },
};

extern "C" void playArcadeCarPanelExit(void *menu) {
    startTransitiveScript(reinterpret_cast<ArcadeCarPanel *>(menu)->panel, carPanelExitScript);
}

const MenuCommand carPanelEnterScript[2] = {
    { MenuCommand::Fade, { 0 }, 0, 0, { 2.0f, 0.5f }, 1 },
    { MenuCommand::Stop, { 0 }, 0, 0, { 0.0f }, 1 },
};

extern "C" void playArcadeCarPanelEnter(void *menu) {
    startTransitiveScript(reinterpret_cast<ArcadeCarPanel *>(menu)->panel, carPanelEnterScript);
}

namespace gt2k_menu {

void initTrialColorBar(SelectionWidgets *widgets) {
    TrialCarWidgetsView *view = reinterpret_cast<TrialCarWidgetsView *>(widgets);
    Object *parent = view->layers[view->currentLayer];
    view->modelShadow = new CarModelShadow();
    CarModelShadow *shadow = view->modelShadow;
    shadow->m_posX.setPosition(0.0f);
    shadow->m_posY.setPosition(0.0f);
    shadow->m_scaleX = 0.0f;
    shadow->m_scaleY = 0.0f;
    shadow->setPriority(view->carModel->priority() + 0.5f);
    shadow->attachTo(parent);
}

} // namespace gt2k_menu

extern "C" const MenuCommand g_arcadeOverlayInAnim[3] = {
    { MenuCommand::SetBounds, { 0 }, 0, 0, { 0.0f }, 0 },
    { MenuCommand::Resize, { 0 }, 0, 0, { 4.0f, 4.0f, 0.5f }, 1 },
    { MenuCommand::Stop, { 0 }, 0, 0, { 0.0f }, 1 },
};

namespace gt2k_menu {

void ArcadeOverlayOwner::showOverlay() {
    resetTransitiveScript(overlay);
    startTransitiveScript(overlay, g_arcadeOverlayInAnim);
}

} // namespace gt2k_menu

extern "C" const MenuCommand g_arcadeOverlayOutAnim[3] = {
    { MenuCommand::Resize, { 0 }, 0, 0, { -4.0f, -4.0f, 0.5f }, 1 },
    { MenuCommand::SetBounds, { 0 }, 0, 0, { 0.0f }, 0 },
    { MenuCommand::Stop, { 0 }, 0, 0, { 0.0f }, 1 },
};

namespace gt2k_menu {

void ArcadeOverlayOwner::hideOverlay() {
    resetTransitiveScript(overlay);
    startTransitiveScript(overlay, g_arcadeOverlayOutAnim);
}

int DriverSelectPages::selectCarRow(int result) {
    DriverPage *driver = reinterpret_cast<DriverPage *>(this);
    PlayerPanels *panels = reinterpret_cast<PlayerPanels *>(this);
    ArcadeControl *arcade = reinterpret_cast<ArcadeControl *>(this);
    widgets()->positionCarPanel(0);
    panels->refreshColor();
    int locked = entryMode == 6;
    do {
        SmartIndexT<int> *cursor = &trialCar;
        SmartIndexT<int> *paint = &color;
        if (keys()->left || keys()->right) {
            int moved = 0;
            if (keys()->left) moved = cursor->move(-1);
            else if (keys()->right) moved = cursor->move(1);
            if (moved) {
                playMenuSe(10);
                driver->refreshCar();
            } else playMenuSe(4);
        } else if (keys()->up || keys()->down) {
            int moved = 0;
            if (keys()->up) moved = paint->move(-1);
            else if (keys()->down) moved = paint->move(1);
            if (moved) {
                panels->refreshColor();
                playMenuSe(3);
            } else playMenuSe(4);
        } else if (keys()->confirm || keys()->cancel) {
            if (keys()->confirm && arcade->carRestricted(trialCar.rawValue(), 0)) {
                playMenuSe(4);
            } else if (keys()->confirm) {
                playMenuSe(5);
                result = 1;
                break;
            } else if (keys()->cancel && !locked) {
                playMenuSe(1);
                result = 0;
                break;
            }
        }
        onUpdate();
    } while (!m_idleExpired);
    return result;
}

int DriverSelectPages::selectHandling(int result) {
    widgets()->positionCarPanel(2);
    do {
        SmartIndexT<int> *cursor = &handling;
        if (keys()->left || keys()->right) {
            int moved = 0;
            if (keys()->left)
                moved = cursor->move(-1);
            else if (keys()->right)
                moved = cursor->move(1);
            if (moved) {
                options()->updateHandling();
                playMenuSe(3);
            } else {
                playMenuSe(4);
            }
        } else if (keys()->confirm || keys()->cancel) {
            if (keys()->confirm) {
                playMenuSe(5);
                result = 1;
                break;
            } else if (keys()->cancel) {
                playMenuSe(1);
                result = 0;
                break;
            }
        }
        onUpdate();
    } while (!m_idleExpired);
    return result;
}

int DriverSelectPages::selectTransmission(int result) {
    widgets()->positionCarPanel(1);
    do {
        SmartIndexT<int> *cursor = &transmission;
        if (keys()->left || keys()->right) {
            int moved = 0;
            if (keys()->left)
                moved = cursor->move(-1);
            else if (keys()->right)
                moved = cursor->move(1);
            if (moved) {
                options()->updateTransmission();
                playMenuSe(3);
            } else {
                playMenuSe(4);
            }
        } else if (keys()->confirm || keys()->cancel) {
            if (keys()->confirm) {
                playMenuSe(5);
                result = 1;
                break;
            } else if (keys()->cancel) {
                playMenuSe(1);
                result = 0;
                break;
            }
        }
        onUpdate();
    } while (!m_idleExpired);
    return result;
}

int DriverSelectPages::selectTires(int result) {
    widgets()->positionCarPanel(3);
    do {
        SmartIndexT<int> *cursor = &tires;
        if (keys()->left || keys()->right) {
            int moved = 0;
            if (keys()->left)
                moved = cursor->move(-1);
            else if (keys()->right)
                moved = cursor->move(1);
            if (moved)
                playMenuSe(3);
            else
                playMenuSe(4);
        } else if (keys()->confirm || keys()->cancel) {
            if (keys()->confirm) {
                playMenuSe(5);
                result = 1;
                break;
            } else if (keys()->cancel) {
                playMenuSe(1);
                result = 0;
                break;
            }
        }
        onUpdate();
    } while (!m_idleExpired);
    return result;
}

int ArcadeControl::selectCar(int result) {
    RecordsNavigation *page = reinterpret_cast<RecordsNavigation *>(prefix + 0x2e4);
    ScrollLoopControl *scroll = reinterpret_cast<ScrollLoopControl *>(this);
    DriverPage *driver = reinterpret_cast<DriverPage *>(this);
    DriverSelectPages *options = reinterpret_cast<DriverSelectPages *>(this);
    ArcadeOverlayOwner *overlay = reinterpret_cast<ArcadeOverlayOwner *>(this);
    ArcadeHeaderOwner *header = reinterpret_cast<ArcadeHeaderOwner *>(this);
    SmartIndexT<int> *cursor = reinterpret_cast<SmartIndexT<int> *>(&firstCar);
    page->open("ar/select_car", 0);
    page->enter(0);
    createAsyncLoadBuffer(0);
    playPageMovie(&g_mpegSurface, &modeMovie[CarPageMovie]);
    int saved = carSettings()->car;
    cursor->setRange(0, carCount(0));
    cursor->setValue(saved);
    cursor->setClamp(ClampIndex);
    driver->createCars();
    scroll->animateScrollTarget();

    enum { Cancel, ChooseCar, Transmission, Handling, Tires, Complete };
    int step = ChooseCar;
    if (result && !mode) showArcadeClassHeader(header);
    setPageMode(10);
    int done = 0;
    do {
        switch (step) {
        case Cancel:
            result = 0;
            done = 1;
            break;
        case ChooseCar:
            result = options->selectCarRow(result);
            if (result) ++step;
            else --step;
            break;
        case Transmission:
            playArcadeCarPanelExit(this);
            if (result) overlay->showOverlay();
            result = options->selectTransmission(result);
            if (result) {
                if (isCategoryTwo() || firstClass == 5 || firstClass == 6) step += 2;
                else ++step;
            } else {
                --step;
                playArcadeCarPanelEnter(this);
                overlay->hideOverlay();
            }
            break;
        case Handling:
            result = options->selectHandling(result);
            if (result) ++step;
            else --step;
            break;
        case Tires:
            ++step;
            break;
        case Complete:
            result = 1;
            done = 1;
            break;
        }
        options->onUpdate();
        if (driver->expired) break;
    } while (!done);
    if (!result && !mode && !previewOnly) hideArcadeClassHeader(header);
    scroll->runScrollLoop();
    reinterpret_cast<SelectionWidgets *>(this)->clearCars();
    releaseAsyncLoadBuffer();
    carSettings()->car = firstCar;
    page->finish();
    setPageMode(2);
    return result;
}

} // namespace gt2k_menu

__asm__(".globl g_arcadeCarSpecAnim");
