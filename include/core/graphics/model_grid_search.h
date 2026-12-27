#ifndef CORE_GRAPHICS_MODEL_GRID_SEARCH_H
#define CORE_GRAPHICS_MODEL_GRID_SEARCH_H

struct ModelGridPoint {
    char *data;
    float x, y, z;
};

struct ModelGridSearch {
    unsigned magic;
    ModelGridSearch *origin;
    unsigned reserved[2];
    unsigned short width, height;
    ModelGridPoint ***cells;
    float minX, minZ, maxX, maxZ, inverseWidth, inverseHeight;
    int count;
    ModelGridPoint *base;

    void fixup();
    unsigned char *find(float x, float y, float z);
    unsigned index(float x, float y, float z);
};

#endif
