#ifndef CORE_GRAPHICS_FLARE_RESOURCE_H
#define CORE_GRAPHICS_FLARE_RESOURCE_H

struct FlarePointers {
    int count;
    char *items[1];

    void relocate(int delta);
};

struct FlareResource {
    int type;
    FlareResource *base;
    int header[2];
    int size;
    FlarePointers *table;
    void relocate();
};

#endif
