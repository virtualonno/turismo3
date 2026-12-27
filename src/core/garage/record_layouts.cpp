#include "core/garage/garage_records.h"
#include "core/garage/garage_batch_shared.h"
#include "gt3/edition.h"
#include "core/system/serialize.h"
#include "core/garage/status_slots.h"
#include <string.h>
#include "core/garage/reguration_result.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"

StatusGrid::StatusGrid() {
    reset();
}

StatusGrid &StatusGrid::copy(const StatusGrid &source) {
    return *this = source;
}

void StatusGrid::reset() {
    resetRow(0, 0);
    resetRow(0, 1);
    resetRow(1, 0);
    resetRow(1, 1);
    resetRow(2, 0);
    resetRow(2, 1);
    resetAxes(2, 0);
    resetAxes(2, 1);
    resetRow(3, 0);
    resetRow(3, 1);
    resetAxes(3, 0);
    resetAxes(3, 1);
}

void StatusGrid::resetRow(int page, int row) {
    int *values = entries[page][row];
    switch (page) {
    case 0:
        values[0] = 0;
        values[1] = 12;
        values[2] = 14;
        values[3] = 13;
        values[4] = 11;
        values[5] = 16;
        values[6] = 18;
        values[7] = 17;
        values[8] = 15;
        values[9] = 19;
        break;
    case 1:
        values[0] = 1;
        values[1] = 12;
        values[2] = 14;
        values[3] = 13;
        values[4] = 11;
        values[5] = 16;
        values[6] = 18;
        values[7] = 17;
        values[8] = 15;
        values[9] = 19;
        break;
    case 2:
        values[0] = 20;
        values[1] = 27;
        values[2] = 28;
        values[3] = 26;
        values[4] = 25;
        values[5] = 24;
        values[6] = 21;
        values[7] = 22;
        values[8] = 29;
        values[9] = 23;
        break;
    case 3: {
        values[0] = 20;
        values[1] = 27;
        values[2] = 28;
#if !GT3_REVISED_CONTROLLER_AXES
        values[3] = 25;
        values[4] = 22;
        values[5] = 24;
        values[6] = 21;
        values[7] = 29;
        values[8] = 26;
        values[9] = 23;
#else
        values[3] = 30;
        values[4] = 33;
        values[5] = 26;
        values[6] = 23;
        values[7] = 21;
        values[8] = 24;
        values[9] = 19;
#endif
        break;
    }
    }
}

void StatusGrid::resetAxes(int page, int row) {
    int *values = axes[page - 2][row];
    values[2] = 1024;
    values[3] = 512;
    values[0] = 0;
    values[1] = 0;
    values[4] = 0;
    values[5] = 256;
    values[6] = 0;
    values[7] = 256;
}

StatusCodes statusCodes[] = {
    { -1, -1, -1 }, { 0, 2, 2 }, { 0, 0, 0 }, { 0, 259, 259 },
    { 0, 515, 515 }, { 0, 258, 258 }, { 0, 514, 514 }, { 0, 257, 257 },
    { 0, 513, 513 }, { 0, 256, 256 }, { 0, 512, 512 }, { 32, -1, 9 },
    { 64, -1, 10 }, { 16, -1, 8 }, { 128, -1, 11 }, { 8, -1, 13 },
    { 2, -1, 15 }, { 4, -1, 12 }, { 1, -1, 14 }, { 2048, -1, -1 },
    { 0, 0, -1 }, { 1, -1, -1 }, { 2, -1, -1 }, { 4, -1, -1 },
    { 8, -1, -1 }, { 16, -1, -1 }, { 32, -1, -1 }, { 0, 1, -1 },
    { 0, 2, -1 }, STATUS_CODES_TAIL,
};

int StatusGrid::secondCode(int page, int row, int column) const {
    return statusCodes[get(page, row, column)].second;
}

int StatusGrid::firstCode(int page, int row, int column) const {
    return statusCodes[get(page, row, column)].first;
}

int StatusGrid::thirdCode(int page, int row, int column) const {
    return statusCodes[get(page, row, column)].third;
}

void StatusGrid::set(int page, int row, int column, int value) {
    entries[page][row][column] = value;
}

int StatusGrid::get(int page, int row, int column) const {
    return entries[page][row][column];
}

void setWheelSteerMin(unsigned int grid, unsigned int value, unsigned int row, unsigned int page) {
    ((StatusGrid *)grid)->axes[page - 2][row][1] = value;
}

void setWheelSteerMax(unsigned int grid, unsigned int value, unsigned int row, unsigned int page) {
    ((StatusGrid *)grid)->axes[page - 2][row][2] = value;
}

void setWheelSteerCenter(unsigned int grid, unsigned int value, unsigned int row, unsigned int page) {
    ((StatusGrid *)grid)->axes[page - 2][row][3] = value;
}

void setWheelThrottleMin(unsigned int grid, unsigned int value, unsigned int row, unsigned int page) {
    ((StatusGrid *)grid)->axes[page - 2][row][4] = value;
}

void setWheelThrottleMax(unsigned int grid, unsigned int value, unsigned int row, unsigned int page) {
    ((StatusGrid *)grid)->axes[page - 2][row][5] = value;
}

void setWheelBrakeMin(unsigned int grid, unsigned int value, unsigned int row, unsigned int page) {
    ((StatusGrid *)grid)->axes[page - 2][row][6] = value;
}

void setWheelBrakeMax(unsigned int grid, unsigned int value, unsigned int row, unsigned int page) {
    ((StatusGrid *)grid)->axes[page - 2][row][7] = value;
}

int getWheelSteerMin(unsigned int grid, unsigned int row, unsigned int page) {
    return ((StatusGrid *)grid)->axes[page - 2][row][1];
}

int getWheelSteerMax(unsigned int grid, unsigned int row, unsigned int page) {
    return ((StatusGrid *)grid)->axes[page - 2][row][2];
}

int getWheelSteerCenter(unsigned int grid, unsigned int row, unsigned int page) {
    return ((StatusGrid *)grid)->axes[page - 2][row][3];
}

int getWheelThrottleMin(unsigned int grid, unsigned int row, unsigned int page) {
    return ((StatusGrid *)grid)->axes[page - 2][row][4];
}

int getWheelThrottleMax(unsigned int grid, unsigned int row, unsigned int page) {
    return ((StatusGrid *)grid)->axes[page - 2][row][5];
}

int getWheelBrakeMin(unsigned int grid, unsigned int row, unsigned int page) {
    return ((StatusGrid *)grid)->axes[page - 2][row][6];
}

int getWheelBrakeMax(unsigned int grid, unsigned int row, unsigned int page) {
    return ((StatusGrid *)grid)->axes[page - 2][row][7];
}

int getWheelCalibrationEnabled(unsigned int grid, unsigned int row, unsigned int page) {
    return ((StatusGrid *)grid)->axes[page - 2][row][0];
}

void setWheelCalibrationEnabled(unsigned int grid, unsigned int row, unsigned int page, unsigned int value) {
    ((StatusGrid *)grid)->axes[page - 2][row][0] = value;
}

int statusGridPackedSize(void) {
    return sizeof(StatusGrid);
}

#include "core/garage/garage_records.h"
#include "core/garage/garage_batch_shared.h"
#include "gt3/edition.h"
#include "core/system/serialize.h"
#include "core/garage/status_slots.h"
#include <string.h>

const char *GarageRecordTail::load(const void *source) {
    memcpy(this, source, sizeof(data));
    return (const char *)source + sizeof(data);
}

char *GarageRecordTail::write(void *dest) const {
    memcpy(dest, this, sizeof(data));
    return (char *)dest + sizeof(data);
}
