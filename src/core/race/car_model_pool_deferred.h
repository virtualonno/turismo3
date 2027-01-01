#ifndef GT3_CORE_RACE_CAR_MODEL_POOL_DEFERRED_H
#define GT3_CORE_RACE_CAR_MODEL_POOL_DEFERRED_H

#ifdef __GNUG__
#pragma interface
#endif

extern "C" inline void *identityMenuPlayer(void *player) {
    return player;
}

struct RaceCarModel {
    void *buffer;
    CarModelState modelState;
    RaceTireModel slots[4];
    int f_66c[4][4];
    int f_6ac;
    int f_6b0;
    int f_6b4;
    int f_6b8;

    static void *operator new(unsigned int size);
    static void operator delete(void *ptr, unsigned int size);
    RaceCarModel();
    virtual ~RaceCarModel();
};

struct CarModelPoolDeferred {
    static void setRaceCarModelRecordCar(unsigned int param_0, unsigned int param_1) __asm__("setRaceCarModelRecordCar__FUiUi");
    static unsigned long raceCarModelRecordCar(unsigned int param_0) __asm__("raceCarModelRecordCar__FUi");
    static void setRaceCarModelColorIndex(unsigned int param_0, unsigned int param_1) __asm__("setRaceCarModelColorIndex__FUiUi");
    static unsigned long raceCarModelColorIndex(unsigned int param_0) __asm__("raceCarModelColorIndex__FUi");
    static MenuPlayer *setRootPlayerSlot(void *menu, int slot) __asm__("setRootPlayerSlot__FPvi");
    static unsigned char *carSlotAt(unsigned char *base, int index) __asm__("carSlotAt__FPUci");
    static unsigned long entryModelRecordValue(unsigned int param_0) __asm__("entryModelRecordValue__FUi");
    static void freeModelBlock(void *block) __asm__("freeModelBlock__FPv");
    static void *resetModelPool(void *buffer, int bytes) __asm__("resetModelPool__FPvi");
    static void *clearModelPool() __asm__("clearModelPool__Fv");
};

inline void CarModelPoolDeferred::setRaceCarModelRecordCar(unsigned int param_0, unsigned int param_1) {
    reinterpret_cast<DepthOfFieldOwnerView *>(param_0)->field_6ac = param_1;
}

inline unsigned long CarModelPoolDeferred::raceCarModelRecordCar(unsigned int param_0) {
    return (int)reinterpret_cast<DepthOfFieldOwnerView *>(param_0)->field_6ac;
}

inline void CarModelPoolDeferred::setRaceCarModelColorIndex(unsigned int param_0, unsigned int param_1) {
    reinterpret_cast<DepthOfFieldOwnerView *>(param_0)->field_6b0 = param_1;
}

inline unsigned long CarModelPoolDeferred::raceCarModelColorIndex(unsigned int param_0) {
    return (int)reinterpret_cast<DepthOfFieldOwnerView *>(param_0)->field_6b0;
}

inline MenuPlayer *CarModelPoolDeferred::setRootPlayerSlot(void *menu, int slot) {
    MenuPlayer *player = (MenuPlayer *)identityCarModelPtr(getRoot__Q29gt2k_menu10RenderBase(menu));
    player->slot = slot;
    return player;
}

extern "C" inline void *entryActivityModelStatePtr(void *entry)
    __asm__("getRoot__Q29gt2k_menu10RenderBase") __attribute__((weak));
extern "C" inline void *entryActivityModelStatePtr(void *entry) {
    return static_cast<char *>(entry) + 4;
}

inline unsigned char *CarModelPoolDeferred::carSlotAt(unsigned char *base, int index) {
    return base + (index * 396 + 60);
}

inline unsigned long CarModelPoolDeferred::entryModelRecordValue(unsigned int param_0) {
    return ((IndexedRecordHandle *)param_0)->inner->value;
}

inline ModelBlockOwner *EntryActivity::allocateModelBlock() {
    return static_cast<ModelBlockOwner *>(raceModelArena.alloc());
}

inline void CarModelPoolDeferred::freeModelBlock(void *block) {
    raceModelArena.free(block);
}

inline void *CarModelPoolDeferred::resetModelPool(void *buffer, int bytes) {
    return raceModelArena.reset(buffer, bytes, ModelBlockSize);
}

inline void *CarModelPoolDeferred::clearModelPool() {
    return raceModelArena.clear();
}

#endif
