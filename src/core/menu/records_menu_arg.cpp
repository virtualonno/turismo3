#include <string.h>
#include "core/menu/result_text.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#include "core/garage/reguration_result.h"

#define RECORDS_MENU_ARG_OWNER
#include "core/menu/records_menu_arg.h"

extern const char *getMcTrackPrefix(unsigned long carCode);
extern const char *getMcTrackSuffix(unsigned long carCode);

namespace gt2k_menu {

static const int INVALID_RECORD_TIME = 0x157529ff;

char *formatRecordTime(char *buf, int timeMs) {
    formatResultTime(buf, timeMs);
    return buf;
}

char *formatRecordCar(char *buf, unsigned long carCode) __asm__("formatRecordCar__9gt2k_menuPci");

char *formatRecordCar(char *buf, unsigned long carCode) {
    if (carCode == 0) {
        buf[0] = '\0';
        return buf;
    }
    strcpy(buf, getMcTrackPrefix(carCode));
    strcat(buf, " ");
    strcat(buf, getMcTrackSuffix(carCode));
    return buf;
}

int RecordsMenuArgCompulsory::getRecordCount() const {
    return 12;
}

bool RecordsMenuArgCompulsory::isValid(int rank) const {
    return gt2k_game::getGameStatus()->compulsoryRecords.getTime(m_courseIndex, rank) != INVALID_RECORD_TIME;
}

char *RecordsMenuArgCompulsory::formatRecord(int rank, char *buf) const {
    return formatRecordTime(buf, gt2k_game::getGameStatus()->compulsoryRecords.getTime(m_courseIndex, rank));
}

const char *RecordsMenuArgCompulsory::getDate(int rank) const {
    return gt2k_game::getGameStatus()->compulsoryRecords.getCarCode(m_courseIndex, rank);
}

unsigned int RecordsMenuArgCompulsory::getDriver(int rank) const {
    return gt2k_game::getGameStatus()->compulsoryRecords.getDate(m_courseIndex, rank);
}

char *RecordsMenuArgCompulsory::formatCarName(int, char *buf) const {
    buf[0] = '\0';
    return buf;
}

const char *RecordsMenuArgCompulsory::getCarColor(int rank) const {
    return gt2k_game::getGameStatus()->compulsoryRecords.getDriverName(m_courseIndex, rank);
}

void RecordsMenuArgCompulsory::getFlag(int rank) const {
    gt2k_game::getGameStatus()->compulsoryRecords.eraseEntry(m_courseIndex, rank);
}

int RecordsMenuArgCompulsory::canEditName(int rank) const {
    return gt2k_game::getGameStatus()->compulsoryRecords.isPlayer(m_courseIndex, rank);
}

RecordsMenuArgFreeTT::RecordsMenuArgFreeTT(const char *courseName) {
    strcpy(m_courseName, courseName);
}

int RecordsMenuArgFreeTT::getRecordCount() const {
    return 12;
}

bool RecordsMenuArgFreeTT::isValid(int rank) const {
    return gt2k_game::getGameStatus()->freeTTRecords.getTime(m_courseName, rank) != INVALID_RECORD_TIME;
}

char *RecordsMenuArgFreeTT::formatRecord(int rank, char *buf) const {
    return formatRecordTime(buf, gt2k_game::getGameStatus()->freeTTRecords.getTime(m_courseName, rank));
}

const char *RecordsMenuArgFreeTT::getDate(int rank) const {
    return gt2k_game::getGameStatus()->freeTTRecords.getCarCode(m_courseName, rank);
}

unsigned int RecordsMenuArgFreeTT::getDriver(int rank) const {
    return gt2k_game::getGameStatus()->freeTTRecords.getDate(m_courseName, rank);
}

char *RecordsMenuArgFreeTT::formatCarName(int rank, char *buf) const {
    return formatRecordCar(buf, gt2k_game::getGameStatus()->freeTTRecords.getCarId(m_courseName, rank));
}

const char *RecordsMenuArgFreeTT::getCarColor(int rank) const {
    return gt2k_game::getGameStatus()->freeTTRecords.getDriverName(m_courseName, rank);
}

void RecordsMenuArgFreeTT::getFlag(int rank) const {
    gt2k_game::getGameStatus()->freeTTRecords.eraseEntry(m_courseName, rank);
}

int RecordsMenuArgLicense::getRecordCount() const {
    return 6;
}

bool RecordsMenuArgLicense::isValid(int rank) const {
    return gt2k_game::getGameStatus()->licenseRecords.testTime(m_category, m_testIndex, rank) != INVALID_RECORD_TIME;
}

char *RecordsMenuArgLicense::formatRecord(int rank, char *buf) const {
    return formatRecordTime(buf, gt2k_game::getGameStatus()->licenseRecords.testTime(m_category, m_testIndex, rank));
}

const char *RecordsMenuArgLicense::getDate(int rank) const {
    return gt2k_game::getGameStatus()->licenseRecords.getCarCode(m_category, m_testIndex, rank);
}

unsigned int RecordsMenuArgLicense::getDriver(int rank) const {
    return gt2k_game::getGameStatus()->licenseRecords.testDate(m_category, m_testIndex, rank);
}

char *RecordsMenuArgLicense::formatCarName(int, char *buf) const {
    buf[0] = '\0';
    return buf;
}

const char *RecordsMenuArgLicense::getCarColor(int rank) const {
    return gt2k_game::getGameStatus()->licenseRecords.getDriverName(m_category, m_testIndex, rank);
}

void RecordsMenuArgLicense::getFlag(int rank) const {
    gt2k_game::getGameStatus()->licenseRecords.eraseEntry(m_category, m_testIndex, rank);
}

int RecordsMenuArgMachinetest::getRecordCount() const {
    return 12;
}

bool RecordsMenuArg_0_400::isValid(int rank) const {
    return gt2k_game::getGameStatus()->machineTestRecords.getTime(0, rank) != INVALID_RECORD_TIME;
}

char *RecordsMenuArg_0_400::formatRecord(int rank, char *buf) const {
    return formatRecordTime(buf, gt2k_game::getGameStatus()->machineTestRecords.getTime(0, rank));
}

const char *RecordsMenuArg_0_400::getDate(int rank) const {
    return gt2k_game::getGameStatus()->machineTestRecords.getCarCode(0, rank);
}

unsigned int RecordsMenuArg_0_400::getDriver(int rank) const {
    return gt2k_game::getGameStatus()->machineTestRecords.getDate(0, rank);
}

char *RecordsMenuArg_0_400::formatCarName(int rank, char *buf) const {
    return formatRecordCar(buf, gt2k_game::getGameStatus()->machineTestRecords.getCarId(0, rank));
}

const char *RecordsMenuArg_0_400::getCarColor(int rank) const {
    return gt2k_game::getGameStatus()->machineTestRecords.getDriverName(0, rank);
}

void RecordsMenuArg_0_400::getFlag(int rank) const {
    gt2k_game::getGameStatus()->machineTestRecords.eraseEntry(0, rank);
}

bool RecordsMenuArg_0_1000::isValid(int rank) const {
    return gt2k_game::getGameStatus()->machineTestRecords.getTime(1, rank) != INVALID_RECORD_TIME;
}

char *RecordsMenuArg_0_1000::formatRecord(int rank, char *buf) const {
    return formatRecordTime(buf, gt2k_game::getGameStatus()->machineTestRecords.getTime(1, rank));
}

const char *RecordsMenuArg_0_1000::getDate(int rank) const {
    return gt2k_game::getGameStatus()->machineTestRecords.getCarCode(1, rank);
}

unsigned int RecordsMenuArg_0_1000::getDriver(int rank) const {
    return gt2k_game::getGameStatus()->machineTestRecords.getDate(1, rank);
}

char *RecordsMenuArg_0_1000::formatCarName(int rank, char *buf) const {
    return formatRecordCar(buf, gt2k_game::getGameStatus()->machineTestRecords.getCarId(1, rank));
}

const char *RecordsMenuArg_0_1000::getCarColor(int rank) const {
    return gt2k_game::getGameStatus()->machineTestRecords.getDriverName(1, rank);
}

void RecordsMenuArg_0_1000::getFlag(int rank) const {
    gt2k_game::getGameStatus()->machineTestRecords.eraseEntry(1, rank);
}

bool RecordsMenuArgMaxSpeed::isValid(int rank) const {
    return gt2k_game::getGameStatus()->machineTestRecords.getMaxSpeed(2, rank) != 0.0f;
}

char *RecordsMenuArgMaxSpeed::formatRecord(int rank, char *buf) const {
    formatResultSpeed(buf, gt2k_game::getGameStatus()->machineTestRecords.getMaxSpeed(2, rank));
    return buf;
}

const char *RecordsMenuArgMaxSpeed::getDate(int rank) const {
    return gt2k_game::getGameStatus()->machineTestRecords.getCarCode(2, rank);
}

unsigned int RecordsMenuArgMaxSpeed::getDriver(int rank) const {
    return gt2k_game::getGameStatus()->machineTestRecords.getDate(2, rank);
}

char *RecordsMenuArgMaxSpeed::formatCarName(int rank, char *buf) const {
    return formatRecordCar(buf, gt2k_game::getGameStatus()->machineTestRecords.getCarId(2, rank));
}

const char *RecordsMenuArgMaxSpeed::getCarColor(int rank) const {
    return gt2k_game::getGameStatus()->machineTestRecords.getDriverName(2, rank);
}

void RecordsMenuArgMaxSpeed::getFlag(int rank) const {
    gt2k_game::getGameStatus()->machineTestRecords.eraseEntry(2, rank);
}

} // namespace gt2k_menu
