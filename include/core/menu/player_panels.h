#ifndef GT3_CORE_MENU_PLAYER_PANELS_H
#define GT3_CORE_MENU_PLAYER_PANELS_H

#include "gt3/edition.h"

#include "core/menu/car_preview_color_manager.h"
#include "core/menu/mini_cursor.h"

namespace gt2k_menu {

struct CarModelObject;
struct CircleGauge;
struct ScrollTarget;

struct PlayerInput {
    char state[200];
    int up, down, left, right;
    char buttons[16];
    int accept, cancel;
};

struct PlayerIndices {
    SmartIndexT<int> category, car;
    char carState[8];
    SmartIndexT<int> color, handling, transmission;
    char setup[24];
};

struct SpecificationItems {
    Item *power, *torque, *handling, *speed, *acceleration;
    CircleGauge *handlingGauge, *speedGauge, *accelerationGauge;
};

struct PlayerPanels {
    PlayerInput firstPad;
    char firstPadState[68];
    PlayerInput secondPad;
    char secondPadState[68];
    int panelState, frames, expired;
    char inputState[0x2e4 - 628];
    struct Page {
        char directory[0x1dc];
        const void *resources;
        char settings[0xae4 - 0x1e0];
        int active;
        Object *roots[2];
        const void *getResources() const { return resources; }
        Object *root() const { return roots[active]; }
    } page;
    char state[0xe40 - 0x2e4 - sizeof(Page)];
    int previewSlots[2];
    char buffers[0xe50 - 0xe48];
    CarPreviewColorManager firstPreview, secondPreview;
    int courseSel;
    char courseState[0x38dc - 0x38c4];
    PlayerIndices first, second;
#if !GT3_DUAL_MPEG_RPC
    char menuState[0x3a28 - 0x3a0c];
#else
    char menuState[0x3a48 - 0x3a0c];
#endif
    Item *firstTitle;
    char layoutHead[92];
    ScrollTarget *courseLogoTarget;
    char layoutTail[32];
    MiniCursor *firstCursor;
    ScrollTarget *colorNameTarget;
    char detailsTail[4];
    Item *firstHost;
    CarModelObject *firstModel;
    MiniCursor *firstCarCursor;
    Item *cursorLabel, *colorSelection;
    Item *firstChip, *firstDrive, *colorName;
    SpecificationItems firstSpecs;
    char options[40];
    MiniCursor *secondCursor;
    Item *secondHost;
    CarModelObject *secondModel;
    MiniCursor *secondCarCursor;
    Item *secondTitle;
    char secondDetails[4];
    Item *secondChip, *secondDrive;
    SpecificationItems secondSpecs;
    enum Step { Cancel, OpenClass, Class, OpenCar, Car, OpenTransmission, Transmission,
                OpenHandling, Handling, Ready, Complete };
    void openClass(int player);
    void closeClass(int player);
    void updateClassBadge(int player);
    void openCar(int player);
    void closeCar(int player);
    void openSpecifications(int player);
    void closeSpecifications(int player);
    void refreshCar(int player);
    CarModelObject *createCarModel(const char *key, int player);
    int classInput(int *, int);
    int carInput(int *, int);
    int transmissionInput(int *, int);
    int handlingInput(int *, int);
    int advance(int *step, int other, int *result, int player);
    void closePage(int page, int player);
    void refreshColor();
    void updateColorName();
    void updateCourseLogo();
};

} // namespace gt2k_menu

#endif
