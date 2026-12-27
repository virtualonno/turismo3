#ifndef CORE_GRAPHICS_DISPLAY_LIST_H
#define CORE_GRAPHICS_DISPLAY_LIST_H

/* One VIF packet of a display list. */
struct PglDisplayListBlock {
    void *packet;
    unsigned short qwc;
    unsigned short primitive; /* what the block callback receives first, or 0 */
};

/* A display list as produced by the strip builder: a header followed by its packet
   table. One from a file points at its packets relative to its base address. */
struct PglDisplayList {
    unsigned int base;
    char *data;
    unsigned char type;
    unsigned char flags;
    unsigned short blockCount;
    unsigned short vertexCount;
    unsigned short triangleCount;
    PglDisplayListBlock blocks[1];
};

#endif
