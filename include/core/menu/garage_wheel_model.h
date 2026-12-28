#ifndef GT3_CORE_MENU_GARAGE_WHEEL_MODEL_H
#define GT3_CORE_MENU_GARAGE_WHEEL_MODEL_H

namespace gt2k_menu {

struct GarageWheelModel {
    unsigned char renderPrefix[0x624];
    int loadedFlag;
    unsigned char pathPrefix[0x668 - 0x628];
    char path[0x6a8 - 0x668];
    char name[0x6ec - 0x6a8];
    int state;
    int stateTail;
    int ready;

    void setWheelName(const char *wheelName);
};

} // namespace gt2k_menu

#endif
