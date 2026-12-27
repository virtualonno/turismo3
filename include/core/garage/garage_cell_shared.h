#ifndef GT3_CORE_GARAGE_GARAGE_CELL_SHARED_H
#define GT3_CORE_GARAGE_GARAGE_CELL_SHARED_H

struct GarageCarCellState {
    unsigned char reserved[552];
    unsigned int hasCarSpec;
};

struct GarageCellHeader {
    void *next;
    void *prev;
    const char *vtable;
};

struct GarageWheelCell {
    void *previous;
    void *next;
    const void *dispatch;
    int present;
    char name[64];
};

#endif
