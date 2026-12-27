#ifndef CORE_MENU_CAR_PREVIEW_COLOR_MANAGER_H
#define CORE_MENU_CAR_PREVIEW_COLOR_MANAGER_H

#include "core/race/race_entry.h"

struct CarEquipmentState;

extern "C" void destroyCarEquipments(void *spec, int flags);

/* The car shown in the menus, and the colors its database entry offers. */
struct CarPreviewColorManager {
    unsigned char showRoom[0x1348];
    EntryCarSpec spec;
    EntryCarSpec *active;

    CarPreviewColorManager();
    ~CarPreviewColorManager() { destroyCarEquipments(&spec, 2); }
    void clearActive();
    void setEquipment(const CarEquipmentState *src);
    const char *recordString();
    unsigned long carId();
    int valueA();
    int valueB();
    int getColorList();
    void setColorBox(void *outColors, int flags);
    const char *getColorName(int index);
    int isFirstSettingSpecial();
    EntryCarSpec *getActive();
};

CarPreviewColorManager *getCarPreviewManager(void);
void selectCarPreviewCode(void *mgr, const char *code);

#endif
