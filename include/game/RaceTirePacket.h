#ifndef INCLUDE_GAME_RACETIREPACKET_H
#define INCLUDE_GAME_RACETIREPACKET_H

#include "core/graphics/model_commands.h"
#include "core/graphics/tire_model.h"

struct RaceTirePacket : TirePacket {
    struct Callback : ModelSet::Callback {
        int detail;     // which of the wheel's levels of detail to draw
        Callback();
        virtual ~Callback();
        virtual int select(int index) __asm__("coreStubReturnZeroSix__Fv");
        virtual int chooseLevel(float size) __asm__("raceTireModelIndex__FUi");
    };
    int hasFace;        // draws the brake behind the wheel
    int flatWheel;      // a flat face stands in for the wheel's model
    TireModelBase *model;
    PglDisplayList *variantFace, *face;
    Callback callback;
    RaceTirePacket();
    virtual ~RaceTirePacket();
    virtual TStripChunk *buildPacket(TStripChunk *buffer) __asm__("buildFaces__16TireDetailPacketP11TStripChunk");
    virtual int prepareStripPass(int pass) __asm__("setPass__16TireDetailPacketi");
    virtual void buildOuterStrips(TStripBuilder *builder, const TirePoint *ring) __asm__("buildStrip__16TireDetailPacketP13TStripBuilderPC9TirePoint");
    virtual void buildInnerStrips(TStripBuilder *builder, const TirePoint *ring) __asm__("buildInner__16TireDetailPacketP13TStripBuilderPC9TirePoint");
};

#endif
