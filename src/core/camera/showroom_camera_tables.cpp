#define CORE_CAMERA_NO_PRINT_STATE
#include "core/camera/menu_car_camera.h"
#include "core/camera/showroom_camera.h"
#include "core/system/database_io.h"

extern "C" int databaseFileSize__FPCciP17DatabaseIoContext(const char *, int, DatabaseIoContext *);
extern "C" void *memalign__6pdistdUiUi(unsigned int, unsigned int);
extern "C" void readShowroomCameraTables(ShowroomFbi *dst);

extern const char showroomDebugFormat[] = "(%f, %f, %f) %f %f %f\n";
extern const char showroomSinglePath[] = "menu/showroom_single.fbi";
static ShowroomFbi *g_showroom_table = 0;

extern "C" int showroomCameraFlag(ShowroomFbi *entry, int bit) {
    return (entry->flags >> bit) & 1;
}

float showroomCameraFloat(unsigned int param_0, unsigned int param_1) {
    return *(float *)(unsigned char *)(param_0 + (param_1 << 2) + 16);
}

extern "C" float *showroomCameraFloatPtr(ShowroomFbi *entry, int idx) {
    return &entry->floats[idx];
}

extern "C" void loadShowroomCameraTables(void) {
    int sz = databaseFileSize__FPCciP17DatabaseIoContext(showroomSinglePath, 1, &databaseIoContext);
    ShowroomFbi *buf = (ShowroomFbi *)memalign__6pdistdUiUi(64, sz * 11);
    g_showroom_table = buf;
    readShowroomCameraTables(buf);
}

extern "C" int showroomCameraIndex(const MenuCarCamera *camera) {
    switch (camera->mode) {
    case 0: return 0;
    case 1:
    case 2: return 1;
    case 3: return 2;
    case 4: return 3;
    case 5: return 4;
    case 6: return 5;
    case 7: return 6;
    case 8: return 7;
    case 9: return 8;
    case 10: return 9;
    case 11: return 10;
    }
    return 0;
}

extern "C" void readShowroomCameraTables(ShowroomFbi *dst) {
    const char *names[11] = {
        showroomSinglePath,
        "menu/showroom_split.fbi",
        "menu/showroom_compulsory.fbi",
        "menu/showroom_dealer.fbi",
        "menu/showroom_garage.fbi",
        "menu/showroom_wheel.fbi",
        "menu/showroom_wheelshop.fbi",
        "menu/showroom_carwash.fbi",
        "menu/showroom_prize.fbi",
        "menu/showroom_oilchange.fbi",
        "menu/showroom_buycar.fbi"
    };
    for (int i = 0; i < 11; ++i)
        readDatabaseFile(names[i], &dst[i], 0, 1, &databaseIoContext);
}

extern "C" int showroomCameraFlagAt(ShowroomFbi *arr, int bit, int idx) {
    return showroomCameraFlag(&arr[idx], bit);
}

extern "C" float showroomCameraValue(ShowroomFbi *arr, int fidx, int idx) {
    return showroomCameraFloat((unsigned int)&arr[idx], (unsigned int)fidx);
}

extern "C" float *showroomCameraValues(ShowroomFbi *arr, int fidx, int idx) {
    return showroomCameraFloatPtr(&arr[idx], fidx);
}

extern "C" ShowroomFbi *showroomCameraTable(void) {
    return g_showroom_table;
}
