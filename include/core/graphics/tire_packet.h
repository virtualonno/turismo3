#ifndef CORE_GRAPHICS_TIRE_PACKET_H
#define CORE_GRAPHICS_TIRE_PACKET_H

#include "core/graphics/strip_builder.h"
#include "core/graphics/tire_dimensions.h"
#include "core/graphics/wheel_layout.h"

struct TirePoint {
    float x;
    float y;
};

struct TireShape : WheelTexture {};

struct TireOwner : TireDimensions {
    int enabled;
    int hasModel;
    TireShape *shape;
    WheelLayout *layout;
};

/* State codes of the strips in a tire's display lists: what the callback prepares. */
enum TireStripState {
    TIRE_PLAIN = 0,        /* nothing */
    TIRE_RUBBER = 2,       /* the tread and sidewalls: the tire's own texture and shine */
    TIRE_ADDED_FACE = 12,  /* the common texture, added over the brake disc */
    TIRE_WHEEL_FACE = 13   /* the wheel as one flat face, at the lowest detail */
};

/* Display-list producer for a tire.  GNU v2 places the virtual table
   pointer after the data members, at +0x2c. */
class TirePacket {
public:
    float stripStart;    // start of the strip along the axle
    float random;        /* rand() scaled to [0, 1) by the constructor */
    int segments;        /* divisions of the unit ring */
    int bevelShoulder;   // bevel the shoulder between tread and sidewall
    int hasTread;        /* emit the tread strip (virtual slot 6) */
    int hasInnerWall;    /* emit the second side wall (virtual slot 5) */
    TireOwner *owner;
    PglDisplayList *lists[3];
    int built;

    TirePacket();
    virtual ~TirePacket();
    virtual TStripChunk *buildPacket(TStripChunk *buffer);
    virtual int prepareStripPass(int pass);
    virtual void buildOuterStrips(TStripBuilder *builder, const TirePoint *ring);
    virtual void buildInnerStrips(TStripBuilder *builder, const TirePoint *ring);
    virtual void buildTreadOverlayStrip(TStripBuilder *builder, const TirePoint *ring);

    void setupPacket(float stripStart, TireOwner *owner, int segments, int bevelShoulder, int hasInnerWall, int hasTread);
    void drawPacket();
    void drawTreadOverlay();
    void bindStripCallback();
    float bevelRatio();
    void emitTreadBand(TStripBuilder *builder, const TirePoint *ring, int textured, int colored, int flip);
    void emitSidewallBand(TStripBuilder *builder, const TirePoint *ring, int textured, int colored, int flip, int side);
    void emitShoulderBevel(TStripBuilder *builder, const TirePoint *ring, int textured, int colored, int flip, int side);
    void emitDiscCap(TStripBuilder *builder, const TirePoint *ring, int side);
    void emitTreadFadeBand(TStripBuilder *builder, const TirePoint *ring);
    void buildUnitRing(TirePoint *ring);
    int isPacketBuilt() const;
};

#endif
