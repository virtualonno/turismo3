#ifndef CORE_GARAGE_SETTING_ARCHIVE_H
#define CORE_GARAGE_SETTING_ARCHIVE_H

#ifdef __GNUG__
#pragma interface
#endif

#include "core/garage/save_summary.h"
#include "core/system/serialize.h"

struct CarEquipmentState;
extern CarEquipmentState *copyEquipment(CarEquipmentState *dest, const CarEquipmentState *src);
extern "C" {
void constructCarEquipments(void *self);
void destroyCarEquipments(void *self, int flags);
}

struct SavedEquipment {
    unsigned long carId;
    unsigned long keys[29];
    int gearRatios[8];
    int finalGear;
    int autoSetting;
    int brakeBalance;
    int vcd;
    int lsdInit;
    int downforceF;
    int downforceR;
    int asmLevel;
    int tcsLevel;
    int assistA;
    int assistB;
    int assistC;
    int assistD;
    int suspExtra[20];
    int lsdExtra[6];
    int gearExtra;
    int aycExtra;
    int aycTail[2];
    int tireExtra[4];
    int tireTail;
};

struct SettingEquipment {
    SavedEquipment saved;
    unsigned char runtime[24];
    SettingEquipment() { constructCarEquipments(this); }
    ~SettingEquipment() { destroyCarEquipments(this, 2); }
};

struct SettingArchive : Serialize::Base {
#ifdef SETTING_ARCHIVE_OUT_OF_LINE
    SettingArchive();
    virtual ~SettingArchive();
#else
    SettingArchive() {}
    virtual ~SettingArchive() {}
#endif
    SettingEquipment storage;
    unsigned long courseId;

    Serialize::ClassInfo *getClassInfo();
    int getDataSize();
    int getMajorVer();
    int getMinorVer();
    const void *unpackData(const void *buf, void *dst);
    void *packData(void *buf);
    void getMeta(void *out) __asm__("fillSummary__14SettingArchiveP14SettingSummary");
    void fillSummary(SettingSummary *out);
    int applyToCar(CarEquipmentState *car) const;
    void assign(const CarEquipmentState *car);
};

extern Serialize::ClassInfo g_settingClassInfo;
extern SettingArchive *g_settingArchive;

#endif
