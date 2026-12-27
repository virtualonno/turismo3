#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"

extern "C" {

char *getGameStatus__9gt2k_gamev();

void copyRaceOptions(int *out)
{
    int *data = (int *)(getGameStatus__9gt2k_gamev() + 0x2ff38);
    int first = data[7], second = data[8];
    out[0] = first;
    out[1] = second;
    int fourth = data[12], third = data[11];
    out[3] = fourth;
    out[2] = third;
    out[4] = data[13];
    out[5] = data[14];
}

}
