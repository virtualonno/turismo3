#ifndef GT3_CORE_GARAGE_GARAGE_CAR_CELL_H
#define GT3_CORE_GARAGE_GARAGE_CAR_CELL_H

// A garage car seen as its list links and its car information, each with a vtable.
struct GarageCarCell {
    GarageCarCell *next, *previous;
    void *cellVtable;
    unsigned char padding[4];
    struct {
        unsigned char data[0x1dc];
        void *vtable;
    } information;
};

void destroyGarageCarCell(void *cell, int flags) __asm__("_$_Q29gt2k_menut4Cell1Z9GarageCar");

// Fills in the type information of the garage list cell on first use.
void *rtti_tf_GarageCarCell(void) __asm__("__tfQ29gt2k_menut4Cell1Z9GarageCar");

#endif
