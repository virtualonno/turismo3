#ifndef GT3_CORE_MENU_SCENE_LIGHT_RIG_H
#define GT3_CORE_MENU_SCENE_LIGHT_RIG_H

class ShowRoomCar;
struct CarModelState;
struct MenuCarCamera;
struct MenuTireState;

struct SceneLightRig {
    ShowRoomCar *car;
    MenuCarCamera *camera;

    int facingWheel();
    void drawModel(CarModelState *model, MenuTireState *tires, int reflected, int drawTire);
};

void applySceneLights(const SceneLightRig *rig, int flipY);

#endif
