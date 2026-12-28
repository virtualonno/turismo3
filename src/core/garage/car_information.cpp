#include "core/garage/car_information_flags.h"
#include "core/garage/car_part_records.h"
#include "core/garage/garage_car_info.h"
#include "core/garage/parameter_database.h"
#include "core/race/engine_condition.h"
#include "core/race/race_entry.h"
#include "core/system/serialize.h"
#include "core/system/virtual_slot.h"
#include <string.h>
#include "core/system/rtti_runtime.h"

// Use the out-of-line EE memcpy for the two serialized spans.
static void *(*const copyRecord)(void *, const void *, unsigned int) = memcpy;

struct CarEquipmentState;

extern unsigned long usesHundredfoldCredits(void);

CarEquipmentState *copyEquipment(CarEquipmentState *dest, const CarEquipmentState *src);
unsigned long equipmentKey(const CarEquipmentState *car, int type);

int brakePartType(const void *parts);
int brakeControllerPartType(const void *parts);
int vcdPartType(const void *parts);
int transmissionPartType(const void *parts);
int suspensionType(const void *parts);
int otherPartType(const void *parts);
int aeroPartType(const void *parts);
int asmPartType(const void *parts);
int tcsPartType(const void *parts);
int weightReductionPartType(const void *parts);
int portPolishPartType(const void *parts);
int engineBalancePartType(const void *parts);
int displacementPartType(const void *parts);
int computerPartType(const void *parts);
int naTunePartType(const void *parts);
int turbinePartType(const void *parts);
int flywheelPartType(const void *parts);
int clutchPartType(const void *parts);
int propellerShaftPartType(const void *parts);
int intercoolerPartType(const void *parts);
int mufflerPartType(const void *parts);

struct CarInformationBaseEntry {
    void *typeInfo;
    unsigned int offset;
};

__asm__(".comm __ti18CarSaveInformation,8,8\n"
        ".comm __ti14CarInformation,16,16");

extern "C" {
void constructCarEquipments(void *equipments);
void destroyCarEquipments(void *equipments, int flags);
void *rtti_tf_CarEquipments(void) __asm__("__tf13CarEquipments");
extern int rtti_ti_CarEquipments[4] __asm__("__ti13CarEquipments");
extern int rtti_ti_CarSaveInformation[2] __asm__("__ti18CarSaveInformation");
extern int rtti_ti_CarInformation[4] __asm__("__ti14CarInformation");
void *rtti_tf_CarInformation(void) __asm__("__tf14CarInformation");
void *rtti_tf_CarSaveInformation(void) __asm__("__tf18CarSaveInformation");
void destroyCellValue(char *car, int flags) __asm__("_$_14CarInformation");
}

extern const VirtualSlot carEntryDispatch[2] __attribute__((aligned(8)));

struct CarInfoBase {
    unsigned char saved[464];
    unsigned char runtime[12];
    const void *vtable;
    unsigned char tail[20];

    CarInfoBase() { constructCarEquipments(this); }
    ~CarInfoBase() { destroyCarEquipments(this, 0); }
};

struct GarageCarInfoInit : CarInfoBase {
    EngineCondition engine;

    GarageCarInfoInit();
    GarageCarInfoInit(const RegulationDatabase *db);
};

GarageCarInfoInit::GarageCarInfoInit()
    : CarInfoBase(), engine() {
    vtable = &carEntryDispatch;
    resetCarInfo(reinterpret_cast<GarageCarInfo *>(this));
}

GarageCarInfoInit::GarageCarInfoInit(const RegulationDatabase *db)
    : CarInfoBase(), engine() {
    vtable = &carEntryDispatch;
    resetCarInfo(reinterpret_cast<GarageCarInfo *>(this));
    copyDatabaseView(runtime, db);
}

extern "C" void destroyCellValue(char *car, int flags) {
    CarInfoBase *info = reinterpret_cast<CarInfoBase *>(car);
    info->vtable = &carEntryDispatch;
    destroyCarEquipments(car, flags);
}

void resetCarInfo(GarageCarInfo *car) {
    copyDatabaseView(car->database, &g_regulationDatabase);
    memset(&car->service, 0, sizeof(car->service));
}

CarInformationFlags &CarInformationFlags::operator=(const CarInformationFlags &src) {
    GarageCarInfo *dstInfo = reinterpret_cast<GarageCarInfo *>(this);
    const GarageCarInfo *srcInfo = reinterpret_cast<const GarageCarInfo *>(&src);
    ::copyEquipment(reinterpret_cast<CarEquipmentState *>(dstInfo),
                    reinterpret_cast<const CarEquipmentState *>(srcInfo));
    copyRecord(&dstInfo->service, &srcInfo->service, sizeof(dstInfo->service));
    return *this;
}

void CarInformationFlags::set(int index) {
    GarageCarInfo *info = reinterpret_cast<GarageCarInfo *>(this);
    if (index >= 87) return;
    info->service.parts[index >> 3] |= 1 << (index & 7);
    if (index == 56) set(67);
    else if (index == 57) set(68);
    else if (index == 58) set(69);
    else if (index == 59) set(70);
    else if (index == 60) set(71);
    else if (index == 61) set(72);
    else if (index == 62) set(73);
    else if (index == 63) set(74);
    else if (index == 64) set(75);
    else if (index == 65) set(76);
}

void CarInformationFlags::clear(int index) {
    GarageCarInfo *info = reinterpret_cast<GarageCarInfo *>(this);
    if (index < 87) {
        info->service.parts[index >> 3] &= ~(1 << (index & 7));
    }
}

int CarInformationFlags::test(int index) const {
    const GarageCarInfo *info = reinterpret_cast<const GarageCarInfo *>(this);
    return (info->service.parts[index >> 3] >> (index & 7)) & 1;
}

int getCarPrice(void *spec) {
    EntryCarSpec *car = static_cast<EntryCarSpec *>(spec);
    unsigned long id = car->id;
    void *db = car->database;
    const int *record = static_cast<int *>(findCarDatabaseRecord(db, 30, id));
    int price = record[59];
    if (reinterpret_cast<int (*)(void *)>(usesHundredfoldCredits)(db))
        price *= 100;
    return price;
}

// These two records end before their price in car_part_records.h.
struct PricedSteering : SteeringRecord {
    int unusedTail;
    int price;
};
struct PricedTractionControl : TractionControlRecord {
    int unusedTail;
    int price;
};

int CarParts::lookup(int index) const {
    int type = category(index);
    unsigned long id = equipmentKey(reinterpret_cast<const CarEquipmentState *>(this), index);
    if (!id) return -1;
    return lookup(type, id);
}

#define PART_PRICE(Record) \
    ((const Record *)findCarDatabaseRecord(database, category, partId))->price

// The price of a part, or -1 where the table has none.
int CarParts::lookup(int category, unsigned long partId) const {
    int price = -1;
    if (!findCarDatabaseRecord(database, category, partId)) {
        return price;
    }
    switch (category) {
    case PART_TABLE_BRAKE: price = PART_PRICE(BrakeRecord); break;
    case PART_TABLE_BRAKE_CONTROLLER: price = PART_PRICE(BrakeControllerRecord); break;
    case PART_TABLE_STEERING: price = PART_PRICE(PricedSteering); break;
    case PART_TABLE_LIGHT_WEIGHT: price = PART_PRICE(LightWeightRecord); break;
    case PART_TABLE_AERO: price = PART_PRICE(AeroRecord); break;
    case PART_TABLE_PORT_POLISH: price = PART_PRICE(TorqueScaleRecord); break;
    case PART_TABLE_ENGINE_BALANCE: price = PART_PRICE(EngineTuneRecord); break;
    case PART_TABLE_DISPLACEMENT: price = PART_PRICE(TorqueScaleRecord); break;
    case PART_TABLE_COMPUTER: price = PART_PRICE(TorqueScaleRecord); break;
    case PART_TABLE_NA_TUNE: price = PART_PRICE(EngineTuneRecord); break;
    case PART_TABLE_TURBINE: price = PART_PRICE(TurbineRecord); break;
    case PART_TABLE_CENTER_DIFF: price = PART_PRICE(CenterDiffRecord); break;
    case PART_TABLE_FLYWHEEL: price = PART_PRICE(FlywheelRecord); break;
    case PART_TABLE_CLUTCH: price = PART_PRICE(ClutchRecord); break;
    case PART_TABLE_PROPELLER_SHAFT: price = PART_PRICE(PropellerShaftRecord); break;
    case PART_TABLE_GEARBOX: price = PART_PRICE(TransmissionRecord); break;
    case PART_TABLE_SUSPENSION: price = PART_PRICE(SuspensionRecord); break;
    case PART_TABLE_INTERCOOLER: price = PART_PRICE(TorqueScaleRecord); break;
    case PART_TABLE_MUFFLER: price = PART_PRICE(TorqueScaleRecord); break;
    case PART_TABLE_LSD: price = PART_PRICE(LsdRecord); break;
    case PART_TABLE_TRACTION_CONTROL: price = PART_PRICE(PricedTractionControl); break;
    case PART_TABLE_STABILITY_CONTROL: price = PART_PRICE(StabilityControlRecord); break;
    case PART_TABLE_WHEEL: price = PART_PRICE(WheelRecord); break;
    // The compound table holds no price. This reads four points of its lateral curve as one.
    case PART_TABLE_TIRE_COMPOUND: price = PART_PRICE(TireRecord); break;
    case PART_TABLE_FRONT_TIRE: price = PART_PRICE(TireRecord); break;
    }
    typedef int (*CreditScaleFn)(const void *);
    if (reinterpret_cast<CreditScaleFn>(usesHundredfoldCredits)(database)) {
        price *= 100;
    }
    return price;
}

#undef PART_PRICE

int CarInformationFlags::load(unsigned long key) {
    GarageCarInfo *info = reinterpret_cast<GarageCarInfo *>(this);
    if (!info->setCarId(key)) return 0;
    collectFlags();
    if (info->mode == 2) {
        set(66);
        set(77);
    }
    return 1;
}

void CarInformationFlags::collectFlags() {
    GarageCarInfo *info = reinterpret_cast<GarageCarInfo *>(this);
    // The stock equipment pass queries brake part type twice.
    set(brakePartType(info));
    set(brakePartType(info));
    set(brakeControllerPartType(info));
    set(transmissionPartType(info));
    set(suspensionType(info));
    set(info->firstSetting());
    set(info->secondSetting());
    set(vcdPartType(info));
    set(otherPartType(info));
    set(aeroPartType(info));
    set(asmPartType(info));
    set(tcsPartType(info));
    set(weightReductionPartType(info));
    set(portPolishPartType(info));
    set(engineBalancePartType(info));
    set(displacementPartType(info));
    set(computerPartType(info));
    set(naTunePartType(info));
    set(turbinePartType(info));
    set(flywheelPartType(info));
    set(clutchPartType(info));
    set(propellerShaftPartType(info));
    set(intercoolerPartType(info));
    set(mufflerPartType(info));
}

int CarParts::hasPart(int index) const {
    unsigned long id = equipmentKey(reinterpret_cast<const CarEquipmentState *>(this), index);
    int present = 1;
    if (!id) present = 0;
    return present;
}

int carInfoPackedSize(void) {
    return 508;
}

// The serialized record skips the live database handle.
const unsigned char *CarInformationFlags::read(const unsigned char *src) {
    GarageCarInfo *info = reinterpret_cast<GarageCarInfo *>(this);
    copyRecord(info, src, sizeof(CarSaveEquipments));
    src += sizeof(CarSaveEquipments);
    copyRecord(&info->service, src, sizeof(info->service));
    return src + sizeof(info->service);
}

unsigned char *CarInformationFlags::write(unsigned char *dst) const {
    const GarageCarInfo *info = reinterpret_cast<const GarageCarInfo *>(this);
    copyRecord(dst, info, sizeof(CarSaveEquipments));
    dst += sizeof(CarSaveEquipments);
    copyRecord(dst, &info->service, sizeof(info->service));
    return dst + sizeof(info->service);
}

int carPartResalePrice(const GarageCarInfo *car, int type) {
    return reinterpret_cast<const CarParts *>(car)->lookup(type) / 4;
}

int carResalePrice(const GarageCarInfo *car) {
    return getCarPrice(const_cast<GarageCarInfo *>(car)) / 4;
}

extern "C" int loadCarFlagsByName(CarInformationFlags *flags, const char *name) {
    return flags->load(carDatabaseKey(name));
}

float carInfoOilLife(unsigned int car) {
    return reinterpret_cast<const GarageCarInfo *>(car)->service.engine.engineDistance;
}

void setCarEngineDistance(GarageCarInfo *car, float distance) {
    car->service.engine.setEngineDistance(distance);
}

unsigned int carDisplayDistance(GarageCarInfo *car) {
    return car->service.engine.displayDistance();
}

void setCarOdometer(GarageCarInfo *car, unsigned int distance) {
    car->service.engine.setOdometer(distance);
}

void setCarWear(GarageCarInfo *car, float wear) {
    car->service.engine.setWear(wear);
}

float carInfoWashLevel(unsigned int car) {
    return reinterpret_cast<const GarageCarInfo *>(car)->service.engine.wear;
}

void changeCarOil(GarageCarInfo *car) {
    car->service.engine.changeOil();
}

void setCarOilDistance(GarageCarInfo *car, float distance) {
    car->service.engine.setOilDistance(distance);
}

float carOilWear(GarageCarInfo *car) {
    return car->service.engine.oilWear();
}

float carInfoPowerScale(unsigned int car) {
    return reinterpret_cast<const GarageCarInfo *>(car)->service.engine.oilDistance;
}

void overhaulCar(GarageCarInfo *car) {
    car->service.engine.overhaul();
}

unsigned long carInfoWearStatePtr(unsigned int car) {
    return reinterpret_cast<int>(&reinterpret_cast<GarageCarInfo *>(car)->service.engine);
}

void setCarEngineCondition(GarageCarInfo *car, const EngineCondition *condition) {
    car->service.engine = *condition;
}

extern const VirtualSlot carEntryDispatch[2] __attribute__((aligned(8))) = {
    { -464, 0, reinterpret_cast<void (*)()>(rtti_tf_CarInformation) },
    { -464, 0, reinterpret_cast<void (*)()>(destroyCellValue) },
};

static const char carInformationName[] __attribute__((aligned(8))) = "14CarInformation";

static const CarInformationBaseEntry carInformationBases[2] __attribute__((aligned(8))) = {
    { rtti_ti_CarEquipments, 0x40000000u },
    { rtti_ti_CarSaveInformation, 0x400001e8u },
};

static const char carSaveInformationName[] __attribute__((aligned(8))) = "18CarSaveInformation";

extern "C" void *rtti_tf_CarInformation(void) {
    if (!rtti_ti_CarInformation[0]) {
        rtti_tf_CarSaveInformation();
        rtti_tf_CarEquipments();
        __rtti_class(rtti_ti_CarInformation, carInformationName, carInformationBases, 2);
    }
    return rtti_ti_CarInformation;
}

extern "C" void *rtti_tf_CarSaveInformation(void) {
    if (!rtti_ti_CarSaveInformation[0]) {
        __rtti_user(rtti_ti_CarSaveInformation, carSaveInformationName);
    }
    return rtti_ti_CarSaveInformation;
}
