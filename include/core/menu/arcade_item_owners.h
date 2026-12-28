#ifndef GT3_CORE_MENU_ARCADE_ITEM_OWNERS_H
#define GT3_CORE_MENU_ARCADE_ITEM_OWNERS_H

#include "gt3/edition.h"
#include "core/menu/car_preview_color_manager.h"
#include "core/menu/object.h"
#include "core/menu/page_manager.h"
#include "core/menu/smart_skip_index.h"

// Views of the arcade control used by the routines that build its car page items.

struct ArcadeSpecOwner {
    unsigned char controlState[0x04c0];
    void *parent;
    char layout[0xe50 - 0x4c4];
    char firstPreview[0x1538];
    char secondPreview[0x1538];

    gt2k_menu::Item *createPowerLabel(int player);
    gt2k_menu::Item *createTorqueLabel(int player);
    gt2k_menu::Item *createDrivetrainSpecItem(const char *name);
};

namespace gt2k_menu {

struct ArcadePreviewOwner {
    unsigned char controlAndPage[0x0e50];
    CarPreviewColorManager firstPreview;
    CarPreviewColorManager secondPreview;
    unsigned char courseSelection[0x38dc - 0x38c0];
    int classIndex0;
    unsigned char firstOptions[0x38f4 - 0x38e0];
    int carId0;
    unsigned char firstCarSelection[0x3974 - 0x38f8];
    int classIndex1;
    unsigned char secondOptions[0x398c - 0x3978];
    int carId1;

    void applyPreviewCar(int player);
};

struct ArcadeColorChipOwner {
    unsigned char controlState[0x04c0];
    void *parent;
    unsigned char pageLayout[0x0e50 - 0x04c4];
    CarPreviewColorManager firstPreview;
    CarPreviewColorManager secondPreview;
    unsigned char selectionState[0x3914 - 0x38c0];
    unsigned char color1[0x39ac - 0x3914];
    unsigned char color2[0x100];

    Item *createColorChipItem(int player);
};

struct ArcadeDriveLayoutOwner {
    unsigned char controlState[0x4c0];
    const void *arg;
    unsigned char pageLayout[0x0e50 - 0x4c4];
    CarPreviewColorManager car1;
    CarPreviewColorManager car2;

    Item *createDriveLayoutItem(int player);
};

struct ItemSlotOwner {
    unsigned char cursorState[0x12c];
    Item *itemA;
    Item *itemB;

    void setItemA(const char *data, const void *arg);
    void setItemB(const char *data, const void *arg);
};

struct ScrollRange;
struct ScrollTarget;
struct TrialCrossBar;
struct MiniCursor;
struct CircleGauge;

struct TimeTrialDocOwner {
    unsigned char inputState[0x2e4];
    PageManager page;
    unsigned char pageTail[0x38f4 - 0x2e4 - sizeof(PageManager)];
    int selection;
#if !GT3_DUAL_MPEG_RPC
    unsigned char selectionState[0x3a1c - 0x38f8];
#else
    unsigned char selectionState[0x3a3c - 0x38f8];
#endif
    Item *arrowL;
    Item *arrowR;
    Item *arrow;
    unsigned char arrowState[0x3a4c - 0x3a48];
    Item *docItem;
    unsigned char docDetails[0x3ad0 - 0x3a50];
    ScrollTarget *target;

    void createTimeTrialDoc();
    void createArrowPair(const ScrollRange &range, const void *arg, Object *parent);
};

struct ArcadeOverlayOwner {
#if !GT3_DUAL_MPEG_RPC
    unsigned char menuState[0x3b1c];
#else
    unsigned char menuState[0x3b3c];
#endif
    void *overlay;

    void showOverlay();
    void hideOverlay();
};

struct DriverPage {
    char inputHead[624];
    int expired;
    char inputTail[0x2e4 - 628];
    PageManager page;
    char state[0xe50 - 0x2e4 - sizeof(PageManager)];
    char preview[0x38f4 - 0xe50];
    SmartCarIndex car;
    SmartIndexT<int> color;
#if !GT3_DUAL_MPEG_RPC
    char controls[0x3a28 - 0x392c];
#else
    char controls[0x3a48 - 0x392c];
#endif
    Item *logo;
    char details[132];
    TrialCrossBar *bar;
    float panelY;
    Item *host, *model;
    MiniCursor *cursor;
    Item *cursorLabel, *colorSelection, *chip, *drive, *colorName;
    Item *power, *torque, *handling, *speed, *acceleration;
    CircleGauge *handlingGauge, *speedGauge, *accelerationGauge;
    Transitive *previewEffect;
    Item *autoOff, *autoOn, *manualOff, *manualOn;
    Item *driftOff, *driftOn, *racingOff, *racingOn;
    char layout[100];
    Item *background;

    void createTrial();
    void createCars();
    void refreshCar();
    void createPreviewEffect();
};

} // namespace gt2k_menu

#endif
