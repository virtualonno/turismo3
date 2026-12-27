#ifndef CORE_CAMERA_SHOWROOM_CAMERA_H
#define CORE_CAMERA_SHOWROOM_CAMERA_H

struct MenuCarCamera;

/* One loaded menu/showroom_*.fbi camera preset. */
struct ShowroomFbi {
    int f0;
    int flags;
    int f8;
    int f12;
    float floats[76];
};

extern "C" {
int showroomCameraIndex(const MenuCarCamera *camera);
float showroomCameraValue(ShowroomFbi *table, int field, int index);
float *showroomCameraValues(ShowroomFbi *table, int field, int index);
ShowroomFbi *showroomCameraTable(void);
}

#endif
