#define SETTING_ARCHIVE_OUT_OF_LINE
#include "core/race/engine_condition.h"
#include "core/race/show_room_car.h"
#include "core/garage/setting_archive.h"
#include "core/system/class_info_storage.h"
#include "core/system/virtual_slot.h"
#include "gt3/edition.h"
#include "core/system/rtti_runtime.h"

SettingArchive *g_settingArchive;

// registerSetting constructs it.
ClassInfoStorage settingClassInfoStorage __asm__("g_settingClassInfo");

extern const char settingClassName[];

extern "C" {
Serialize::Base *slot_currentSettingArchive() __asm__("currentSettingArchive__Fv");
void slot_keepSetting(Serialize::Base *) __asm__("coreEmptyHookFifteen");
void *rtti_tf_SerializeBase(void) __asm__("__tfQ29Serialize4Base");
extern int rtti_ti_SerializeBase[2] __asm__("__tiQ29Serialize4Base");
void slot___tf16SettingSerialize() __asm__("__tf16SettingSerialize");
void slot_getClassInfo__14SettingArchive() __asm__("getClassInfo__14SettingArchive");
void slot__$_14SettingArchive() __asm__("_$_14SettingArchive");
void slot_getDataSize__14SettingArchive() __asm__("getDataSize__14SettingArchive");
void slot_getMajorVer__14SettingArchive() __asm__("getMajorVer__14SettingArchive");
void slot_getMinorVer__14SettingArchive() __asm__("getMinorVer__14SettingArchive");
void slot_checkVersion__Q29Serialize4BasePCvPv() __asm__("checkVersion__Q29Serialize4BasePCvPv");
void slot_unpackData__14SettingArchivePCvPv() __asm__("unpackData__14SettingArchivePCvPv");
void slot_packData__14SettingArchivePv() __asm__("packData__14SettingArchivePv");
void slot_fillSummary__14SettingArchiveP14SettingSummary() __asm__("fillSummary__14SettingArchiveP14SettingSummary");
extern int __ti16SettingSerialize[3];
}
__asm__(".comm __ti16SettingSerialize,12,8\n"
        ".globl _GLOBAL_$F$settingClassName\n"
        "_GLOBAL_$F$settingClassName = _GLOBAL_$F$settingOps\n");

extern const VirtualSlot settingArchiveVtable[10] __asm__("_vt$14SettingArchive");

inline void *operator new(unsigned int, void *address) {
    return address;
}

// Hands out its one live object, so releasing it does nothing.
extern const Serialize::ClassOps settingOps = { slot_currentSettingArchive, slot_keepSetting };

unsigned char *writeSavedEquipment(const SavedEquipment *equipment, unsigned char *dest);
const unsigned char *readSavedEquipment(SavedEquipment *equipment, const unsigned char *src);

Serialize::ClassInfo *SettingArchive::getClassInfo() {
    return &g_settingClassInfo;
}

int SettingArchive::getDataSize() {
    return 464;
}

int SettingArchive::getMajorVer() {
    return 1;
}

/* The Japanese release writes 2086 into saved settings; the later releases write 2087.
   Base::checkVersion reports settings whose version differs. */
#if GT3_SAVED_GAME_RESUME
int SettingArchive::getMinorVer() {
    return 2087;
}
#endif

#if !GT3_SAVED_GAME_RESUME
int SettingArchive::getMinorVer() {
    return 2086;
}
#endif

const void *SettingArchive::unpackData(const void *buf, void *) {
    Serialize::Header header;
    const void *data = readHeader(&header, buf);
    readSavedEquipment(&storage.saved, static_cast<const unsigned char *>(data));
    return data;
}

void *SettingArchive::packData(void *buf) {
    void *data = writeHeader(buf);
    writeSavedEquipment(&storage.saved, static_cast<unsigned char *>(data));
    return data;
}

void SettingArchive::fillSummary(SettingSummary *out) {
    ShowRoomCar car;
    out->kind = SAVE_KIND_SETTING;
    out->carId = g_settingArchive->storage.saved.carId;
    out->courseId = g_settingArchive->courseId;
    EngineCondition cond;
    car.setup(reinterpret_cast<CarEquipments *>(&g_settingArchive->storage.saved), &cond);
    int rpm;
    out->power = static_cast<float>(car.peakPower(&rpm, 0x7073, 0));
}

SettingArchive *currentSettingArchive() {
    return g_settingArchive;
}

extern "C" void coreEmptyHookFifteen(void) {
}

int SettingArchive::applyToCar(CarEquipmentState *car) const {
    SavedEquipment *dst = reinterpret_cast<SavedEquipment *>(car);
    int mismatch = 0;
    if (dst->carId != storage.saved.carId) {
        return -1;
    }
    if (dst->keys[7] == storage.saved.keys[7]) {
        for (int i = 0; i < 8; ++i) {
            dst->gearRatios[i] = storage.saved.gearRatios[i];
        }
        dst->finalGear = storage.saved.finalGear;
        dst->autoSetting = storage.saved.autoSetting;
        dst->gearExtra = storage.saved.gearExtra;
    } else {
        ++mismatch;
    }
    if (dst->keys[6] == storage.saved.keys[6]) {
        dst->brakeBalance = storage.saved.brakeBalance;
    } else {
        ++mismatch;
    }
    if (dst->keys[3] == storage.saved.keys[3]) {
        dst->vcd = storage.saved.vcd;
        dst->lsdInit = storage.saved.lsdInit;
    } else {
        ++mismatch;
    }
    if (dst->keys[14] == storage.saved.keys[14]) {
        dst->downforceF = storage.saved.downforceF;
        dst->downforceR = storage.saved.downforceR;
    } else {
        ++mismatch;
    }
    if (dst->keys[20] == storage.saved.keys[20]) {
        dst->asmLevel = storage.saved.asmLevel;
        dst->tcsLevel = storage.saved.tcsLevel;
        dst->assistA = storage.saved.assistA;
        dst->assistB = storage.saved.assistB;
        dst->assistC = storage.saved.assistC;
        dst->assistD = storage.saved.assistD;
    } else {
        ++mismatch;
    }
    if (dst->keys[8] == storage.saved.keys[8]) {
        dst->suspExtra[0] = storage.saved.suspExtra[0];
        dst->suspExtra[1] = storage.saved.suspExtra[1];
        dst->suspExtra[2] = storage.saved.suspExtra[2];
        dst->suspExtra[3] = storage.saved.suspExtra[3];
        dst->suspExtra[4] = storage.saved.suspExtra[4];
        dst->suspExtra[5] = storage.saved.suspExtra[5];
        dst->suspExtra[6] = storage.saved.suspExtra[6];
        dst->suspExtra[7] = storage.saved.suspExtra[7];
        dst->suspExtra[8] = storage.saved.suspExtra[8];
        dst->suspExtra[9] = storage.saved.suspExtra[9];
        dst->suspExtra[10] = storage.saved.suspExtra[10];
        dst->suspExtra[11] = storage.saved.suspExtra[11];
        dst->suspExtra[12] = storage.saved.suspExtra[12];
        dst->suspExtra[13] = storage.saved.suspExtra[13];
        dst->suspExtra[14] = storage.saved.suspExtra[14];
        dst->suspExtra[15] = storage.saved.suspExtra[15];
        dst->suspExtra[16] = storage.saved.suspExtra[16];
        dst->suspExtra[17] = storage.saved.suspExtra[17];
        dst->suspExtra[18] = storage.saved.suspExtra[18];
        dst->suspExtra[19] = storage.saved.suspExtra[19];
    } else {
        ++mismatch;
    }
    if (dst->keys[9] == storage.saved.keys[9]) {
        dst->lsdExtra[0] = storage.saved.lsdExtra[0];
        dst->lsdExtra[1] = storage.saved.lsdExtra[1];
        dst->lsdExtra[2] = storage.saved.lsdExtra[2];
        dst->lsdExtra[3] = storage.saved.lsdExtra[3];
        dst->lsdExtra[4] = storage.saved.lsdExtra[4];
        dst->lsdExtra[5] = storage.saved.lsdExtra[5];
    } else {
        ++mismatch;
    }
    if (dst->keys[26] == storage.saved.keys[26]) {
        dst->tireExtra[0] = storage.saved.tireExtra[0];
        dst->tireExtra[1] = storage.saved.tireExtra[1];
        dst->tireExtra[2] = storage.saved.tireExtra[2];
        dst->tireExtra[3] = storage.saved.tireExtra[3];
    } else {
        ++mismatch;
    }
    if (dst->keys[27] == storage.saved.keys[27]) {
        dst->aycExtra = storage.saved.aycExtra;
    } else {
        ++mismatch;
    }
    return mismatch;
}

void unregisterSetting() {
    g_settingClassInfo.~ClassInfo();
}

void registerSetting() {
    new (&g_settingClassInfo) Serialize::ClassInfo(settingClassName, &settingOps);
}

void setSettingSerializeTimestamp(unsigned int param_0, unsigned long param_1) {
    *(unsigned long *)(unsigned char *)(param_0 + 496) = param_1;
    return;
}

unsigned long settingSerializeTimestamp(unsigned int param_0) {
    return *(unsigned long *)(unsigned char *)(param_0 + 496);
}

void SettingArchive::assign(const CarEquipmentState *car) {
    copyEquipment(reinterpret_cast<CarEquipmentState *>(&storage.saved), car);
}

float * coreOffsetFloatPtr2 ( float * p ) { return p + 2 ; }

SettingArchive::~SettingArchive() {}

SettingArchive::SettingArchive() {}

const char settingClassName[] = "SettingSerialize";

const VirtualSlot settingArchiveVtable[10] __attribute__((aligned(8))) = {
    VIRTUAL_SLOT(__tf16SettingSerialize),
    VIRTUAL_SLOT(getClassInfo__14SettingArchive),
    VIRTUAL_SLOT(_$_14SettingArchive),
    VIRTUAL_SLOT(getDataSize__14SettingArchive),
    VIRTUAL_SLOT(getMajorVer__14SettingArchive),
    VIRTUAL_SLOT(getMinorVer__14SettingArchive),
    VIRTUAL_SLOT(checkVersion__Q29Serialize4BasePCvPv),
    VIRTUAL_SLOT(unpackData__14SettingArchivePCvPv),
    VIRTUAL_SLOT(packData__14SettingArchivePv),
    VIRTUAL_SLOT(fillSummary__14SettingArchiveP14SettingSummary),
};

extern "C" void *__tf16SettingSerialize(void) {
    if (!__ti16SettingSerialize[0]) {
        rtti_tf_SerializeBase();
        __rtti_si(__ti16SettingSerialize, "16SettingSerialize", rtti_ti_SerializeBase);
    }
    return __ti16SettingSerialize;
}
