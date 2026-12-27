#ifndef CORE_GRAPHICS_STRIP_BUILDER_H
#define CORE_GRAPHICS_STRIP_BUILDER_H

struct PglDisplayList;

/* Header in front of every VIF packet the builder writes.  The packets
   are chained through next so they can later be gathered into a
   display list. */
struct TStripChunk {
    TStripChunk *next;
    int qwc;             /* packet size in quadwords */
    int state;           /* what the block callback receives first, or 0 */
    int reserved;
};

/* Collects triangle strips of up to 64 vertices and writes them out as
   VIF unpack packets for the VU1 strip renderer.  A builder either
   writes packets into a buffer or, in measuring mode, only counts the
   words the same input would need.  GNU v2 places the virtual table
   pointer after the data members, at +0x98c. */
class TStripBuilder {
public:
    enum { kMaxVertices = 64, kMaxStrips = 21 };
    enum VertexFormat { kPosition = 1, kNormal = 2, kTexCoord = 4, kColor = 8 };

    TStripChunk *base;
    TStripChunk *cursor;
    int chunks;
    float position[kMaxVertices][3];
    float normal[kMaxVertices][3];
    float texcoord[kMaxVertices][2];
    unsigned int color[kMaxVertices];
    int stripLength[kMaxStrips];
    int state;
    int primFlags;       /* the GS PRIM of the strips */
    int format;          /* VertexFormat bits of the current vertices */
    int vertexCount;
    int stripVertexCount;
    int stripCount;
    enum Change { Clean, Dirty } stateDirty;
    int totalVertices;
    int totalTriangles;
    int emit;            /* 0 while measuring */
    int measuredWords;

    TStripBuilder();
    explicit TStripBuilder(TStripChunk *buffer);
    virtual ~TStripBuilder();

    void begin(TStripChunk *buffer);
    void beginMeasure();
    void setState(int state);
    void setPrimFlags(int primFlags);
    void addStrip(const float (*position)[3], const float (*normal)[3],
                     const float (*texcoord)[2], const unsigned int *color, int count);
    void addVertex(const float *position, const float *normal, const float *texcoord, const unsigned int *color);
    void endStrip();
    void flush();
    PglDisplayList *finish(int type, int flags);
    int finishMeasure();
    TStripChunk *bufferEnd() const;
};

#endif
