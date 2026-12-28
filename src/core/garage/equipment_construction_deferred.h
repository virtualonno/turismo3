#ifndef GT3_CORE_GARAGE_EQUIPMENT_CONSTRUCTION_DEFERRED_H
#define GT3_CORE_GARAGE_EQUIPMENT_CONSTRUCTION_DEFERRED_H

#ifdef __GNUG__
#pragma interface
#endif

extern "C" void *call_rtti_tf_CarSaveEquipments(void) __asm__("__tf17CarSaveEquipments");

extern "C" inline void *rtti_tf_CarSaveEquipments(void) {
    if (!rtti_ti_CarSaveEquipments[0]) {
        __rtti_user(rtti_ti_CarSaveEquipments, "17CarSaveEquipments");
    }
    return rtti_ti_CarSaveEquipments;
}

extern "C" inline void *rtti_tf_CarEquipments(void) {
    if (!rtti_ti_CarEquipments[0]) {
        rtti_tf_CarDataBase();
        call_rtti_tf_CarSaveEquipments();
        __rtti_class(rtti_ti_CarEquipments, carEquipmentsTypeName, carEquipmentsBases, 2);
    }
    return rtti_ti_CarEquipments;
}

inline int equipmentCarRecordValue246(const void *parts) {
    return equipmentCarRecord(parts)->rawF6;
}

inline ee_u64 equipmentSaveTag(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 480);
}

inline void setEquipmentSaveTag(unsigned int param_0, unsigned int param_1) {
    *(unsigned int *)(unsigned char *)(param_0 + 480) = param_1;
    return;
}

inline ee_u64 carEquipmentsPackedSize(void) {
    return 464;
}

inline ee_u64 equipmentConditionFlags(unsigned int param_0) {
    return *(unsigned short *)(unsigned char *)(param_0 + 18);
}

inline void setEquipmentConditionFlags(unsigned int param_0, unsigned int param_1) {
    *(unsigned short *)(unsigned char *)(param_0 + 18) = param_1;
    return;
}

inline ee_u64 equipmentHeaderFlags(unsigned int param_0) {
    return *(unsigned short *)(unsigned char *)(param_0 + 16);
}

inline CarEquipmentState *assignEquipment(CarEquipmentState *car, const CarEquipmentState *source) {
    return copyEquipment(car, source);
}

inline int entryDefaultSetting(const EntryCarSpec *car) {
    return car->defaultSetting();
}

#if !GT3_CONVERTED_UNITS
inline int carWheelBase(const void *parts) {
    return partRecord3(parts)->wheelBaseMm;
}

inline int entryEnginePower(const void *parts) {
    const EngineRecord *engine = partRecord6(parts);
    return engine->power;
}

inline const char *enginePowerRpmLabel(const EquipmentStringTables *car) {
    const EngineRecord *record = partRecord6(car);
    return stringsTableEntryAt(car->descriptions, record->powerRpmLabel);
}

inline int entryEngineTorque(const void *parts) {
    const EngineRecord *engine = partRecord6(parts);
    return engine->torque;
}

inline const char *engineTorqueRpmLabel(const EquipmentStringTables *car) {
    const EngineRecord *record = partRecord6(car);
    return stringsTableEntryAt(car->descriptions, record->torqueRpmLabel);
}

inline const char *engineDisplacementLabel(const EquipmentStringTables *car) {
    const EngineRecord *record = partRecord6(car);
    return stringsTableEntryAt(car->names, record->displacementLabel);
}

inline int carLength(const void *parts) {
    return partRecord3(parts)->lengthMm;
}

inline int carHeight(const void *parts) {
    return partRecord3(parts)->heightMm;
}

inline int carWidth(const void *parts) {
    return aeroSettings(parts)->widthMm;
}

#endif

inline ee_u64 equipmentHasSpecialFlag(unsigned int param_0) {
    return equipmentCarFlags((const void *)param_0) & 1;
}

inline int isCarNotForSale(const void *parts) {
    return (equipmentCarFlags(parts) >> 1) & 1;
}

inline int equipmentCarFlag2(const void *parts) {
    return (equipmentCarFlags(parts) >> 2) & 1;
}

inline ee_u64 equipmentPaintId(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 8);
}

inline ee_u64 equipmentColorIndex(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 12);
}

inline ee_u64 equipmentCarId(unsigned int param_0) {
    return *(ee_u64 *)(unsigned char *)(unsigned int)param_0;
}

inline void setEquipmentPartId24(unsigned int param_0, ee_u64 param_1) {
    *(ee_u64 *)(unsigned char *)(param_0 + 24) = param_1;
    return;
}

inline void setEquipmentPartId40(unsigned int param_0, ee_u64 param_1) {
    *(ee_u64 *)(unsigned char *)(param_0 + 40) = param_1;
    return;
}

inline void setEquipmentPartId48(unsigned int param_0, ee_u64 param_1) {
    *(ee_u64 *)(unsigned char *)(param_0 + 48) = param_1;
    return;
}

inline void setEquipmentPartId88(unsigned int param_0, ee_u64 param_1) {
    *(ee_u64 *)(unsigned char *)(param_0 + 88) = param_1;
    return;
}

inline void setEquipmentPartId96(unsigned int param_0, ee_u64 param_1) {
    *(ee_u64 *)(unsigned char *)(param_0 + 96) = param_1;
    return;
}

inline void setEquipmentPartId112(unsigned int param_0, ee_u64 param_1) {
    *(ee_u64 *)(unsigned char *)(param_0 + 112) = param_1;
    return;
}

inline void setEquipmentPartId128(unsigned int param_0, ee_u64 param_1) {
    *(ee_u64 *)(unsigned char *)(param_0 + 128) = param_1;
    return;
}

inline void setEquipmentPartId136(unsigned int param_0, ee_u64 param_1) {
    *(ee_u64 *)(unsigned char *)(param_0 + 136) = param_1;
    return;
}

inline void setEquipmentPartId144(unsigned int param_0, ee_u64 param_1) {
    *(ee_u64 *)(unsigned char *)(param_0 + 144) = param_1;
    return;
}

inline void setEquipmentPartId152(unsigned int param_0, ee_u64 param_1) {
    *(ee_u64 *)(unsigned char *)(param_0 + 152) = param_1;
    return;
}

inline void setEquipmentPartId176(unsigned int param_0, ee_u64 param_1) {
    *(ee_u64 *)(unsigned char *)(param_0 + 176) = param_1;
    return;
}

inline void setEquipmentPartId184(unsigned int param_0, ee_u64 param_1) {
    *(ee_u64 *)(unsigned char *)(param_0 + 184) = param_1;
    return;
}

inline void setEquipmentPartId192(unsigned int param_0, ee_u64 param_1) {
    *(ee_u64 *)(unsigned char *)(param_0 + 192) = param_1;
    return;
}

inline void setEquipmentPartId200(unsigned int param_0, ee_u64 param_1) {
    *(ee_u64 *)(unsigned char *)(param_0 + 200) = param_1;
    return;
}

inline void setEquipmentPartId208(unsigned int param_0, ee_u64 param_1) {
    *(ee_u64 *)(unsigned char *)(param_0 + 208) = param_1;
    return;
}

inline void setEquipmentWheelPartId(unsigned int param_0, ee_u64 param_1) {
    *(ee_u64 *)(unsigned char *)(param_0 + 232) = param_1;
    return;
}

inline void clearEquipmentWheelSlot(unsigned int param_0) {
    *(ee_u64 *)(unsigned char *)(param_0 + 232) = 0;
    return;
}

inline void resetEquipmentPair(unsigned long *car, unsigned long key) {
    car[21] = defaultEquipmentKey(car, 12);
    loadTurbineDefaultSettings(reinterpret_cast<EntryCarSpec *>(car));
    car[20] = key;
}

inline void installEquipmentLsd(unsigned int param_0, ee_u64 param_1) {
    *(ee_u64 *)(unsigned char *)(param_0 + 80) = param_1;
    loadLsdDefaultSettings((EntryCarSpec *)param_0);
    return;
}

inline void installEquipmentSuspension(unsigned int param_0, ee_u64 param_1) {
    *(ee_u64 *)(unsigned char *)(param_0 + 72) = param_1;
    loadSuspensionDefaultSettings((EntryCarSpec *)param_0);
    return;
}

inline void installTurbine(EntryOptions *car, unsigned long key) {
    car->keys[17] = defaultEquipmentKey(car, 11);
    car->keys[18] = key;
    loadTurbineDefaultSettings(reinterpret_cast<EntryCarSpec *>(car));
}

inline void installEquipmentCenterDiff(unsigned int param_0, ee_u64 param_1) {
    *(ee_u64 *)(unsigned char *)(param_0 + 120) = param_1;
    resetAeroDownforceSettings((EntryCarSpec *)param_0);
    return;
}

inline void installEquipmentBrakeController(unsigned int param_0, ee_u64 param_1) {
    *(ee_u64 *)(unsigned char *)(param_0 + 32) = param_1;
    resetBrakeControllerSettings((EntryCarSpec *)param_0);
    return;
}

inline void installEquipmentGearbox(unsigned int param_0, ee_u64 param_1) {
    *(ee_u64 *)(unsigned char *)(param_0 + 64) = param_1;
    loadGearboxSettings((EntryCarSpec *)param_0);
    return;
}

inline void installEquipmentAero(unsigned int param_0, ee_u64 param_1) {
    *(ee_u64 *)(unsigned char *)(param_0 + 56) = param_1;
    resetCenterDiffSettings((EntryCarSpec *)param_0);
    return;
}

inline void installEquipmentFrontTire(unsigned int param_0, ee_u64 param_1) {
    *(ee_u64 *)(unsigned char *)(param_0 + 216) = param_1;
    loadStabilityControlDefaultSettings((EntryCarSpec *)param_0);
    return;
}

inline void installEquipmentRearTire(unsigned int param_0, ee_u64 param_1) {
    *(ee_u64 *)(unsigned char *)(param_0 + 224) = param_1;
    loadTractionControlDefaultSettings((EntryCarSpec *)param_0);
    return;
}

inline int otherSettingsValue18(const void *parts) {
    return otherSettings(parts)->maximum;
}

inline int brakeSettingsValue17(const void *parts) {
    return brakeSettings(parts)->frontLevels;
}

inline int brakeSettingsValue21(const void *parts) {
    return brakeSettings(parts)->rearLevels;
}

inline int suspensionSettingsValue43(const void *parts) {
    return suspensionSettings(parts)->boundFront.levels;
}

inline int suspensionSettingsValue50(const void *parts) {
    return suspensionSettings(parts)->reboundFront.levels;
}

inline int suspensionSettingsValue57(const void *parts) {
    return suspensionSettings(parts)->boundRear.levels;
}

inline int suspensionSettingsValue64(const void *parts) {
    return suspensionSettings(parts)->reboundRear.levels;
}

inline int suspensionSettingsValue71(const void *parts) {
    return suspensionSettings(parts)->stabilizer[0].levels;
}

inline int suspensionSettingsValue75(const void *parts) {
    return suspensionSettings(parts)->stabilizer[1].levels;
}

inline int assistSettingsBValue18(const void *parts) {
    return assistSettingsB(parts)->levels;
}

inline int assistSettingsAValue17(const void *parts) {
    return assistSettingsA(parts)->brakeRateLevels;
}

inline int assistSettingsAValue24(const void *parts) {
    return assistSettingsA(parts)->brakeCutLevels;
}

inline int assistSettingsAValue30(const void *parts) {
    return assistSettingsA(parts)->throttleRateLevels;
}

inline int assistSettingsAValue35(const void *parts) {
    return assistSettingsA(parts)->throttleCutLevels;
}

inline void setEquipmentGearRatioAt(unsigned int param_0, unsigned int param_1, unsigned int param_2) {
    *(unsigned int *)(unsigned char *)(param_0 + (param_1 << 2) + 240) = param_2;
    return;
}

inline void setCoreWordField272 ( unsigned int param_0 , unsigned int param_1 ) { * ( unsigned int * ) ( unsigned char * ) ( ( unsigned int ) param_0 + 272 ) = param_1 ; return ; }

inline void setEquipmentFinalDriveRatio(unsigned int param_0, unsigned int param_1) {
    *(unsigned int *)(unsigned char *)(param_0 + 276) = param_1;
    return;
}

inline void setEquipmentSettingAt428(unsigned int param_0, unsigned int param_1) {
    *(unsigned int *)(unsigned char *)(param_0 + 428) = param_1;
    return;
}

inline void setEquipmentSettingAt280(unsigned int param_0, unsigned int param_1) {
    *(unsigned int *)(unsigned char *)(param_0 + 280) = param_1;
    return;
}

inline void setEquipmentSettingAt284(unsigned int param_0, unsigned int param_1) {
    *(unsigned int *)(unsigned char *)(param_0 + 284) = param_1;
    return;
}

inline void setEquipmentSettingAt288(unsigned int param_0, unsigned int param_1) {
    *(unsigned int *)(unsigned char *)(param_0 + 288) = param_1;
    return;
}

inline void setEquipmentSettingAt292(unsigned int param_0, unsigned int param_1) {
    *(unsigned int *)(unsigned char *)(param_0 + 292) = param_1;
    return;
}

inline void setEquipmentSettingAt296(unsigned int param_0, unsigned int param_1) {
    *(unsigned int *)(unsigned char *)(param_0 + 296) = param_1;
    return;
}

inline void setEquipmentSettingAt300(unsigned int param_0, unsigned int param_1) {
    *(unsigned int *)(unsigned char *)(param_0 + 300) = param_1;
    return;
}

inline void setEquipmentSettingAt304(unsigned int param_0, unsigned int param_1) {
    *(unsigned int *)(unsigned char *)(param_0 + 304) = param_1;
    return;
}

inline void setEquipmentSettingAt308(unsigned int param_0, unsigned int param_1) {
    *(unsigned int *)(unsigned char *)(param_0 + 308) = param_1;
    return;
}

inline void setEquipmentSettingAt312(unsigned int param_0, unsigned int param_1) {
    *(unsigned int *)(unsigned char *)(param_0 + 312) = param_1;
    return;
}

inline void setEquipmentSettingAt316(unsigned int param_0, unsigned int param_1) {
    *(unsigned int *)(unsigned char *)(param_0 + 316) = param_1;
    return;
}

inline void setEquipmentSettingAt320(unsigned int param_0, unsigned int param_1) {
    *(unsigned int *)(unsigned char *)(param_0 + 320) = param_1;
    return;
}

inline void setAdjustmentPair1(EntryParts *car, int value) {
    car->settings[SETTING_BOUND_FRONT_1] = car->settings[SETTING_BOUND_FRONT_0] = value;
}

inline void setEquipmentSettingAt364(unsigned int param_0, unsigned int param_1) {
    *(unsigned int *)(unsigned char *)(param_0 + 364) = param_1;
    return;
}

inline void setEquipmentSettingAt368(unsigned int param_0, unsigned int param_1) {
    *(unsigned int *)(unsigned char *)(param_0 + 368) = param_1;
    return;
}

inline void setAdjustmentPair2(EntryParts *car, int value) {
    car->settings[SETTING_REBOUND_FRONT_1] = car->settings[SETTING_REBOUND_FRONT_0] = value;
}

inline void setEquipmentSettingAt372(unsigned int param_0, unsigned int param_1) {
    *(unsigned int *)(unsigned char *)(param_0 + 372) = param_1;
    return;
}

inline void setEquipmentSettingAt376(unsigned int param_0, unsigned int param_1) {
    *(unsigned int *)(unsigned char *)(param_0 + 376) = param_1;
    return;
}

inline void setAdjustmentPair3(EntryParts *car, int value) {
    car->settings[SETTING_BOUND_REAR_1] = car->settings[SETTING_BOUND_REAR_0] = value;
}

inline void setEquipmentSettingAt380(unsigned int param_0, unsigned int param_1) {
    *(unsigned int *)(unsigned char *)(param_0 + 380) = param_1;
    return;
}

inline void setEquipmentSettingAt384(unsigned int param_0, unsigned int param_1) {
    *(unsigned int *)(unsigned char *)(param_0 + 384) = param_1;
    return;
}

inline void setAdjustmentPair4(EntryParts *car, int value) {
    car->settings[SETTING_REBOUND_REAR_1] = car->settings[SETTING_REBOUND_REAR_0] = value;
}

inline void setEquipmentSettingAt388(unsigned int param_0, unsigned int param_1) {
    *(unsigned int *)(unsigned char *)(param_0 + 388) = param_1;
    return;
}

inline void setEquipmentSettingAt392(unsigned int param_0, unsigned int param_1) {
    *(unsigned int *)(unsigned char *)(param_0 + 392) = param_1;
    return;
}

inline void setEquipmentSettingAt324(unsigned int param_0, unsigned int param_1) {
    *(unsigned int *)(unsigned char *)(param_0 + 324) = param_1;
    return;
}

inline void setEquipmentSettingAt328(unsigned int param_0, unsigned int param_1) {
    *(unsigned int *)(unsigned char *)(param_0 + 328) = param_1;
    return;
}

inline void setEquipmentSettingAt340(unsigned int param_0, unsigned int param_1) {
    *(unsigned int *)(unsigned char *)(param_0 + 340) = param_1;
    return;
}

inline void setEquipmentSettingAt344(unsigned int param_0, unsigned int param_1) {
    *(unsigned int *)(unsigned char *)(param_0 + 344) = param_1;
    return;
}

inline void setEquipmentSettingAt332(unsigned int param_0, unsigned int param_1) {
    *(unsigned int *)(unsigned char *)(param_0 + 332) = param_1;
    return;
}

inline void setEquipmentSettingAt336(unsigned int param_0, unsigned int param_1) {
    *(unsigned int *)(unsigned char *)(param_0 + 336) = param_1;
    return;
}

inline void setEquipmentSettingAt348(unsigned int param_0, unsigned int param_1) {
    *(unsigned int *)(unsigned char *)(param_0 + 348) = param_1;
    return;
}

inline void setEquipmentSettingAt352(unsigned int param_0, unsigned int param_1) {
    *(unsigned int *)(unsigned char *)(param_0 + 352) = param_1;
    return;
}

inline void setEquipmentSettingAt396(unsigned int param_0, unsigned int param_1) {
    *(unsigned int *)(unsigned char *)(param_0 + 396) = param_1;
    return;
}

inline void setEquipmentSettingAt400(unsigned int param_0, unsigned int param_1) {
    *(unsigned int *)(unsigned char *)(param_0 + 400) = param_1;
    return;
}

inline void setEquipmentSettingAt404(unsigned int param_0, unsigned int param_1) {
    *(unsigned int *)(unsigned char *)(param_0 + 404) = param_1;
    return;
}

inline void setEquipmentSettingAt412(unsigned int param_0, unsigned int param_1) {
    *(unsigned int *)(unsigned char *)(param_0 + 412) = param_1;
    return;
}

inline void setEquipmentSettingAt420(unsigned int param_0, unsigned int param_1) {
    *(unsigned int *)(unsigned char *)(param_0 + 420) = param_1;
    return;
}

inline void setEquipmentSettingAt408(unsigned int param_0, unsigned int param_1) {
    *(unsigned int *)(unsigned char *)(param_0 + 408) = param_1;
    return;
}

inline void setEquipmentSettingAt416(unsigned int param_0, unsigned int param_1) {
    *(unsigned int *)(unsigned char *)(param_0 + 416) = param_1;
    return;
}

inline void setEquipmentSettingAt424(unsigned int param_0, unsigned int param_1) {
    *(unsigned int *)(unsigned char *)(param_0 + 424) = param_1;
    return;
}

inline void setEquipmentSettingAt432(unsigned int param_0, unsigned int param_1) {
    *(unsigned int *)(unsigned char *)(param_0 + 432) = param_1;
    return;
}

inline void setEquipmentSettingAt444(unsigned int param_0, unsigned int param_1) {
    *(unsigned int *)(unsigned char *)(param_0 + 444) = param_1;
    return;
}

inline int gearSettingsValue17(const void *parts) {
    return gearSettings(parts)->gearCount;
}

inline ee_u64 equipmentGearRatioAt(unsigned int param_0, unsigned int param_1) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + (param_1 << 2) + 240);
}

inline ee_u64 equipmentAutoGearLevel(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 272);
}

inline ee_u64 equipmentFinalDriveRatio(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 276);
}

inline int gearSettingsValue40(const void *parts) {
    return gearSettings(parts)->ratiosFollowSpeed;
}

inline ee_u64 equipmentSettingAt428(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 428);
}

inline ee_u64 equipmentSettingAt280(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 280);
}

inline ee_u64 equipmentSettingAt284(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 284);
}

inline ee_u64 equipmentSettingAt288(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 288);
}

inline ee_u64 equipmentSettingAt292(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 292);
}

inline ee_u64 equipmentSettingAt296(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 296);
}

inline ee_u64 equipmentSettingAt300(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 300);
}

inline ee_u64 equipmentSettingAt304(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 304);
}

inline ee_u64 equipmentSettingAt308(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 308);
}

inline ee_u64 equipmentSettingAt312(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 312);
}

inline ee_u64 equipmentSettingAt316(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 316);
}

inline ee_u64 equipmentSettingAt320(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 320);
}

inline ee_u64 equipmentSettingAt364(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 364);
}

inline ee_u64 equipmentSettingAt368(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 368);
}

inline ee_u64 equipmentSettingAt372(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 372);
}

inline ee_u64 equipmentSettingAt376(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 376);
}

inline ee_u64 equipmentSettingAt380(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 380);
}

inline ee_u64 equipmentSettingAt384(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 384);
}

inline ee_u64 equipmentSettingAt388(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 388);
}

inline ee_u64 equipmentSettingAt392(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 392);
}

inline ee_u64 equipmentSettingAt324(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 324);
}

inline ee_u64 equipmentSettingAt328(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 328);
}

inline ee_u64 equipmentSettingAt340(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 340);
}

inline ee_u64 equipmentSettingAt344(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 344);
}

inline ee_u64 equipmentSettingAt332(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 332);
}

inline ee_u64 equipmentSettingAt336(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 336);
}

inline ee_u64 equipmentSettingAt348(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 348);
}

inline ee_u64 equipmentSettingAt352(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 352);
}

inline ee_u64 equipmentSettingAt396(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 396);
}

inline ee_u64 equipmentSettingAt400(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 400);
}

inline ee_u64 equipmentSettingAt404(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 404);
}

inline ee_u64 equipmentSettingAt412(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 412);
}

inline ee_u64 equipmentSettingAt420(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 420);
}

inline ee_u64 equipmentSettingAt408(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 408);
}

inline ee_u64 equipmentSettingAt416(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 416);
}

inline ee_u64 equipmentSettingAt424(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 424);
}

inline ee_u64 equipmentSettingAt432(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 432);
}

inline ee_u64 equipmentSettingAt444(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 444);
}

inline int gearSettingsValue38(const void *parts) {
    return gearSettings(parts)->minFinalDrive;
}

inline int gearSettingsValue36(const void *parts) {
    return gearSettings(parts)->maxFinalDrive;
}

inline int gearLowerLimit42(const void *parts) {
    return gearSettings(parts)->minTopSpeed;
}

inline int gearUpperLimit42(const void *parts) {
    return gearSettings(parts)->maxTopSpeed;
}

inline int otherLowerLimit17(const void *parts) {
    return otherSettings(parts)->minimum;
}

inline int otherUpperLimit17(const void *parts) {
    return otherSettings(parts)->maximum;
}

inline int aeroLowerLimit17(const void *parts) {
    return aeroSettings(parts)->frontMin;
}

inline int aeroUpperLimit17(const void *parts) {
    return aeroSettings(parts)->frontMax;
}

inline int aeroLowerLimit58(const void *parts) {
    return aeroSettings(parts)->rearMin;
}

inline int aeroUpperLimit58(const void *parts) {
    return aeroSettings(parts)->rearMax;
}

inline int suspensionLowerLimit17(const void *parts) {
    return suspensionSettings(parts)->camber[0].minimum;
}

inline int suspensionUpperLimit17(const void *parts) {
    return suspensionSettings(parts)->camber[0].maximum;
}

inline int suspensionLowerLimit20(const void *parts) {
    return suspensionSettings(parts)->camber[1].minimum;
}

inline int suspensionUpperLimit20(const void *parts) {
    return suspensionSettings(parts)->camber[1].maximum;
}

inline int suspensionLowerLimit23(const void *parts) {
    return suspensionSettings(parts)->toe[0].minimum;
}

inline int suspensionUpperLimit23(const void *parts) {
    return suspensionSettings(parts)->toe[0].maximum;
}

inline int suspensionLowerLimit26(const void *parts) {
    return suspensionSettings(parts)->toe[1].minimum;
}

inline int suspensionUpperLimit26(const void *parts) {
    return suspensionSettings(parts)->toe[1].maximum;
}

inline int suspensionSettingsValue80(const void *parts) {
    return suspensionSettings(parts)->heightLimit[0].minimum;
}

inline int suspensionSettingsValue82(const void *parts) {
    return suspensionSettings(parts)->heightLimit[0].maximum;
}

inline int suspensionSettingsValue86(const void *parts) {
    return suspensionSettings(parts)->heightLimit[1].minimum;
}

inline int suspensionSettingsValue88(const void *parts) {
    return suspensionSettings(parts)->heightLimit[1].maximum;
}

inline int suspensionLowerLimit33(const void *parts) {
    return suspensionSettings(parts)->springRate[0].minimum;
}

inline int suspensionUpperLimit33(const void *parts) {
    return suspensionSettings(parts)->springRate[0].maximum;
}

inline int suspensionLowerLimit36(const void *parts) {
    return suspensionSettings(parts)->springRate[1].minimum;
}

inline int suspensionUpperLimit36(const void *parts) {
    return suspensionSettings(parts)->springRate[1].maximum;
}

inline int differentialLowerLimit19(const void *parts) {
    return differentialSettings(parts)->axles[0].initial.minimum;
}

inline int differentialUpperLimit19(const void *parts) {
    return differentialSettings(parts)->axles[0].initial.maximum;
}

inline int differentialLowerLimit22(const void *parts) {
    return differentialSettings(parts)->axles[0].accel.minimum;
}

inline int differentialUpperLimit22(const void *parts) {
    return differentialSettings(parts)->axles[0].accel.maximum;
}

inline int differentialLowerLimit25(const void *parts) {
    return differentialSettings(parts)->axles[0].decel.minimum;
}

inline int differentialUpperLimit25(const void *parts) {
    return differentialSettings(parts)->axles[0].decel.maximum;
}

inline int differentialLowerLimit29(const void *parts) {
    return differentialSettings(parts)->axles[1].initial.minimum;
}

inline int differentialUpperLimit29(const void *parts) {
    return differentialSettings(parts)->axles[1].initial.maximum;
}

inline int differentialLowerLimit32(const void *parts) {
    return differentialSettings(parts)->axles[1].accel.minimum;
}

inline int differentialUpperLimit32(const void *parts) {
    return differentialSettings(parts)->axles[1].accel.maximum;
}

inline int differentialLowerLimit35(const void *parts) {
    return differentialSettings(parts)->axles[1].decel.minimum;
}

inline int differentialUpperLimit35(const void *parts) {
    return differentialSettings(parts)->axles[1].decel.maximum;
}

inline int setEntryByName(EntryCarSpec *car, const char *name) {
    return car->setCarId(carDatabaseKey(name));
}

inline unsigned long carPartKey(const CarEquipmentState *car, int table, int grade) {
    return findEquipmentStageKey(
        reinterpret_cast<EntryCarSpec *>(const_cast<CarEquipmentState *>(car)), table, grade);
}

extern "C" inline int loadEntryPresetByName(EntryCarSpec *spec, const char *name) {
    return loadEntryPreset(spec, carDatabaseKey(name));
}

#endif
