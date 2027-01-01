#ifndef INCLUDE_GAME_RACETIREMODEL_H
#define INCLUDE_GAME_RACETIREMODEL_H

#if defined(__GNUG__) && defined(RACE_TIRE_MODEL_OWNER)
#pragma interface
#endif

#include "game/RaceTirePacket.h"

#ifdef RACE_TIRE_MODEL_OWNER
#include "core/graphics/tire_resources.h"

extern TireResources *tireResources;
extern void useStripTexture(const PglTexture *texture);

static inline int tireProfileVisible(const TireOwner *owner) {
    int flags = owner->shape->flags;
    int enabled = 0;
    if (((flags >> 1) & 1) || owner->hasModel)
        enabled = flags & 1;
    return enabled;
}

struct RaceTireModelPostDeferred {
    static void setRaceTireModelWheelSlot(unsigned int param_0, unsigned int param_1)
        __asm__("setRaceTireModelWheelSlot__FUiUi");
    static unsigned long raceTireModelWheelSlot(unsigned int param_0)
        __asm__("raceTireModelWheelSlot__FUi");
};

inline void RaceTireModelPostDeferred::setRaceTireModelWheelSlot(unsigned int param_0, unsigned int param_1) {
    *(unsigned int *)(unsigned char *)(param_0 + 72) = param_1;
}

inline unsigned long RaceTireModelPostDeferred::raceTireModelWheelSlot(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 72);
}
#endif

struct RaceTireModel : TireModelBase {
    RaceTirePacket packets[3];      // one per level of detail
    int tireIndex, variantIndex;    // the brake disc, and its caliper or a negative number
    float faceRadius;               // of the disc
    float faceOffset;               // of the disc, from the middle of the tire towards the car
    float variantAngle;             // of the caliper around the disc, in radians

    RaceTireModel();
    virtual ~RaceTireModel();
};

#ifdef RACE_TIRE_MODEL_OWNER
struct RaceTireModelPreDeferred {
    static int tireProfileEnabled(const TireOwner *owner) __asm__("tireProfileEnabled__FPC9TireOwner");
    static unsigned long raceTireModelPacketPtr(unsigned int param_0) __asm__("raceTireModelPacketPtr__FUi");
    static void useTireTexture(const TireModelState *state) __asm__("useTireTexture__FPC14TireModelState");
    static void useTireVariantTexture(const TireModelState *state) __asm__("useTireVariantTexture__FPC14TireModelState");
    static void useCommonTireTexture() __asm__("useCommonTireTexture__Fv");
    static unsigned long raceTireHasWearFlag(unsigned int param_0) __asm__("raceTireHasWearFlag__FUi");
};

inline int RaceTireModelPreDeferred::tireProfileEnabled(const TireOwner *owner) {
    return tireProfileVisible(owner);
}

inline unsigned long RaceTireModelPreDeferred::raceTireModelPacketPtr(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 128);
}

inline TireVariant *TireModelState::variant() const {
    if (variantIndex < 0)
        return 0;
    return &tireResources->variants[variantIndex];
}

inline void RaceTireModelPreDeferred::useTireTexture(const TireModelState *state) {
    int index = tireResources->tireBase + state->tireIndex;
    useStripTexture(tireResources->textures->entries + index);
}

inline void RaceTireModelPreDeferred::useTireVariantTexture(const TireModelState *state) {
    int index = tireResources->variantBase + state->variantIndex;
    useStripTexture(tireResources->textures->entries + index);
}

inline void RaceTireModelPreDeferred::useCommonTireTexture() {
    useStripTexture(tireResources->textures->entries + tireResources->commonTexture);
}

inline int TireModelState::hasVariant() const {
    return variantIndex >= 0;
}

inline unsigned long RaceTireModelPreDeferred::raceTireHasWearFlag(unsigned int param_0) {
    unsigned int val_1;

    val_1 = *(unsigned int *)(unsigned char *)(param_0 + 376) << 4;
    return (unsigned long)*(unsigned int *)(unsigned char *)(val_1 + *(unsigned int *)((unsigned char *)tireResources + 32)) & 1;
}
#endif

#endif
