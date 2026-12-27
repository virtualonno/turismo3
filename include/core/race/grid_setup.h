#ifndef CORE_RACE_GRID_SETUP_H
#define CORE_RACE_GRID_SETUP_H

#include "race_organization.h"

struct GridSetupCall {
    short adjustment;
    short reserved;
    void (*invoke)(void *, RaceOrganization *, int, int);
};

struct GridSetupInfo {
    unsigned char data[84];
    GridSetupCall *dispatch;
};

static inline void preparePlayerGrid(GridSetupInfo *info, RaceOrganization *org) {
    int *count = reinterpret_cast<int **>(org)[6];
    GridSetupCall &call = info->dispatch[14];
    call.invoke(reinterpret_cast<char *>(info) + call.adjustment, org, 1, *count);
    org->resetGrid();
    org->moveGridSlot(0, *count - 1);
}

#endif
