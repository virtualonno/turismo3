#include "core/graphics/strip_builder.h"
#include "core/graphics/pgl_packet.h"

TStripBuilder::TStripBuilder()
{
    beginMeasure();
}

TStripBuilder::TStripBuilder(TStripChunk *buffer)
{
    begin(buffer);
}

TStripBuilder::~TStripBuilder()
{
}

void TStripBuilder::begin(TStripChunk *buffer)
{
    base = buffer;
    chunks = 0;
    primFlags = 0;
    format = 0;
    vertexCount = 0;
    stripVertexCount = 0;
    stripCount = 0;
    totalVertices = 0;
    totalTriangles = 0;
    stateDirty = Dirty;
    cursor = buffer;
    state = -1;
    emit = 1;
    measuredWords = 0;
}

void TStripBuilder::beginMeasure()
{
    begin(0);
    emit = 0;
}

void TStripBuilder::setState(int state)
{
    if (this->state != state) {
        flush();
        this->state = state;
        stateDirty = Dirty;
    }
}

void TStripBuilder::setPrimFlags(int primFlags)
{
    if (this->primFlags != primFlags) {
        flush();
        this->primFlags = primFlags;
    }
}

void TStripBuilder::addStrip(const float (*position)[3], const float (*normal)[3],
                                const float (*texcoord)[2], const unsigned int *color, int count)
{
    int i;

    endStrip();
    for (i = 0; i < count; i++)
        addVertex(position ? position[i] : 0, normal ? normal[i] : 0,
                    texcoord ? texcoord[i] : 0, color ? &color[i] : 0);
    endStrip();
}

void TStripBuilder::addVertex(const float *position, const float *normal, const float *texcoord,
                                const unsigned int *color)
{
    int format = 0;

    if (position)
        format |= kPosition;
    if (normal)
        format |= kNormal;
    if (texcoord)
        format |= kTexCoord;
    if (color)
        format |= kColor;
    if (this->format != format) {
        flush();
        this->format = format;
    }
    if (position) {
        this->position[vertexCount][0] = position[0];
        this->position[vertexCount][1] = position[1];
        this->position[vertexCount][2] = position[2];
    }
    if (normal) {
        this->normal[vertexCount][0] = normal[0];
        this->normal[vertexCount][1] = normal[1];
        this->normal[vertexCount][2] = normal[2];
    }
    if (texcoord) {
        this->texcoord[vertexCount][0] = texcoord[0];
        this->texcoord[vertexCount][1] = texcoord[1];
    }
    if (color)
        this->color[vertexCount] = *color;
    vertexCount++;
    stripVertexCount++;
    if (vertexCount >= kMaxVertices) {
        int i;

        flush();
        i = kMaxVertices - 2;
        addVertex(position ? this->position[i] : 0, normal ? this->normal[i] : 0,
                    texcoord ? this->texcoord[i] : 0, color ? &this->color[i] : 0);
        addVertex(position ? this->position[i + 1] : 0, normal ? this->normal[i + 1] : 0,
                    texcoord ? this->texcoord[i + 1] : 0, color ? &this->color[i + 1] : 0);
    }
}

void TStripBuilder::endStrip()
{
    if (stripVertexCount == 0)
        return;
    if (stripVertexCount < 3) {
        stripVertexCount = 0;
        vertexCount = 0;
        return;
    }
    stripLength[stripCount] = stripVertexCount;
    stripCount++;
    totalTriangles += stripVertexCount - 2;
    stripVertexCount = 0;
    if (kMaxVertices - vertexCount < 3)
        flush();
}

void TStripBuilder::flush()
{
    int i;
    endStrip();
    if (!vertexCount)
        return;
    if (emit) {
        unsigned int *start = (unsigned int *)(cursor + 1);
        unsigned int *p = start;
        float *v;

        /* V4-32 UNPACK of the GIF tag for ST, RGBAQ and XYZF2. */
        p[0] = VIF_UNPACK_GIF_TAG;
        p[1] = GIF_EOP | vertexCount;
        p[2] = GIF_THREE_REGISTERS(primFlags);
        p[3] = GIF_STRIP_REGISTERS;
        p[4] = 0;
        p += 5;

        /* S-8 UNPACK: strip count, then three indices per triangle. */
        *p++ = VIF_UNPACK_LENGTHS | ((stripCount + 1) << 16);
        unsigned char *lengths = (unsigned char *)p;
        *lengths++ = stripCount;
        for (i = 0; i < stripCount; ++i)
            *lengths++ = (stripLength[i] - 2) * 3;
        while ((unsigned int)lengths & 3)
            *lengths++ = 0;
        p = (unsigned int *)lengths;

        /* V3-32 positions and normals, masked V2-32 ST, V4-8 colors. */
        if (format & kPosition) {
            *p++ = VIF_UNPACK_POSITIONS | (vertexCount << 16);
            v = (float *)p;
            for (i = 0; i < vertexCount; ++i) {
                v[0] = position[i][0];
                v[1] = position[i][1];
                v[2] = position[i][2];
                v += 3;
            }
            p = (unsigned int *)v;
        }
        if (format & kNormal) {
            *p++ = VIF_UNPACK_NORMALS | (vertexCount << 16);
            v = (float *)p;
            for (i = 0; i < vertexCount; ++i) {
                v[0] = normal[i][0];
                v[1] = normal[i][1];
                v[2] = normal[i][2];
                v += 3;
            }
            p = (unsigned int *)v;
        }
        if (format & kTexCoord) {
            *p++ = VIF_UNPACK_TEXCOORDS | (vertexCount << 16);
            v = (float *)p;
            for (i = 0; i < vertexCount; ++i) {
                v[0] = texcoord[i][0];
                v[1] = texcoord[i][1];
                v += 2;
            }
            p = (unsigned int *)v;
        }
        if (format & kColor) {
            *p++ = VIF_UNPACK_COLORS | (vertexCount << 16);
            for (i = 0; i < vertexCount; ++i)
                *p++ = color[i];
        }
        while ((unsigned int)p & 15)
            *p++ = 0;
        cursor->qwc = (p - start) / 4;
        if (stateDirty) {
            cursor->state = state;
            stateDirty = Clean;
        } else {
            cursor->state = 0;
        }
        cursor->next = (TStripChunk *)p;
        cursor = (TStripChunk *)p;
    } else {
        /* Four chunk header words, two UNPACK commands and the GIF tag. */
        measuredWords += 10;
        measuredWords += (stripCount + 4) / 4;
        if (format & kPosition)
            measuredWords += 1 + 3 * vertexCount;
        if (format & kNormal)
            measuredWords += 1 + 3 * vertexCount;
        if (format & kTexCoord)
            measuredWords += 1 + 2 * vertexCount;
        if (format & kColor)
            measuredWords += 1 + vertexCount;
        while (measuredWords & 3)
            ++measuredWords;
        stateDirty = Clean;
    }
    ++chunks;
    totalVertices += vertexCount;
    vertexCount = 0;
    stripVertexCount = 0;
    stripCount = 0;
}

PglDisplayList *TStripBuilder::finish(int type, int flags)
{
    flush();
    PglDisplayList *list = (PglDisplayList *)cursor;
    list->type = type;
    list->flags = flags;
    TStripChunk *chunk = base;
    list->base = 0;
    list->blockCount = chunks;
    list->vertexCount = totalVertices;
    list->triangleCount = totalTriangles;
    for (int i = 0; i < chunks; ++i) {
        PglDisplayListBlock *block = &list->blocks[i];
        block->packet = chunk + 1;
        block->qwc = chunk->qwc;
        block->primitive = chunk->state;
        chunk = chunk->next;
    }
    begin((TStripChunk *)(((unsigned int)(list->blocks + chunks) + 15) & ~15));
    return list;
}

int TStripBuilder::finishMeasure()
{
    flush();
    int packetSize = measuredWords * 4;
    int size = chunks * sizeof(PglDisplayListBlock) + packetSize;
    /* Include the 16-byte list header and round up to a quadword. */
    size = (size + 16 + 15) & ~15;
    beginMeasure();
    return size;
}

TStripChunk *TStripBuilder::bufferEnd() const
{
    return cursor;
}
