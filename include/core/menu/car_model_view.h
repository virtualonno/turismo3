#ifndef GT3_CORE_MENU_CAR_MODEL_VIEW_H
#define GT3_CORE_MENU_CAR_MODEL_VIEW_H

namespace gt2k_menu {

/* The car model object's own fields, for code that reaches one without its class. */
struct CarModelView {
    char transform[24];
    float priority;
    char placement[196 - 28];
    void *cameraDispatch; // The camera begins here; its mode follows its table.
    int cameraMode;
    char cameraState[528 - 204];
    struct Scene {
        int setup, camera, depth, raw0c;
        char surfaces[132];
        float x, y, width, height;
    } scene;
    char reserved[4];
    float angle;
    char model[1784 - 700];
    int drawReflection;
    char fades[1824 - 1788];

    void *camera() { return &cameraDispatch; }
};

} // namespace gt2k_menu

#endif
