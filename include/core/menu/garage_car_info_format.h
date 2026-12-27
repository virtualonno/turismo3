#ifndef GT3_CORE_MENU_GARAGE_CAR_INFO_FORMAT_H
#define GT3_CORE_MENU_GARAGE_CAR_INFO_FORMAT_H

/* The page whose items describe two cars: the one the player rides ("current") and the one a
   list or shop has in focus. Item names are the ones the page scripts use. */
struct GarageCarInfoFormatter {
    unsigned char m_page[0xe50];
    int m_power; /* before the last part was fitted; car_previous_torque prints it */

    void formatCurrentCarModel(char *out);
    void formatCurrentCarModelAndLabel(char *out);
    void formatCurrentCarPower(char *out);
    void formatFocusedCarMileage(char *out);
    void formatFocusedCarDriveType(char *out);
    void formatShowRoomPeakPower(char *out);
    void formatShowRoomPeakTorque(char *out);
    void formatSpecDisplacement(char *out);
    void formatSpecLength(char *out);
    void formatSpecHeight(char *out);
    void formatSpecWheelBase(char *out);
    void formatSpecWidth(char *out);
    void formatPreviousCarPower(char *out);
    void formatCarCount(char *out);
    void formatTotalDistance(char *out);
    void *spawnCurrentCarModel(int resources, int index, int layout, int mode);
    void *spawnWheelPageCar(int resources, int index, int layout, int mode);
    void *spawnFocusedCar(int resources, int index, int layout, int mode);
    void *spawnFocusedCarInBuyColor(int resources, int index, int layout, int mode);
    static int hasCurrentGarageCar();
};

#endif
