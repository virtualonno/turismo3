#include "core/graphics/flare.h"
#include "core/graphics/flare_resource.h"
#include "core/hud/flare_element.h"

struct FlareGroup {
    int count;
    FlareElement elements[1];
};

static inline void relocateFlarePointer(char *&item, int delta) {
    item += delta;
}

void addFlareGroup(const FlareGroup *group, FlareClass *flare);

void FlareResource::relocate() {
    if (!size) {
        table = 0;
        return;
    }
    int delta = (char *)this - (char *)base;
    base = this;
    if (delta && table) {
        table = (FlarePointers *)((char *)table + delta);
        table->relocate(delta);
    }
}

void FlarePointers::relocate(int delta) {
    int n = count;
    for (int i = 0; i < n; ++i) {
        if (items[i])
            relocateFlarePointer(items[i], delta);
    }
}

void submitFlareGroups(FlareResource *resource, FlareClass *flare, int group) {
    if (!resource->table) return;
    if (group < 0) {
        for (int i = 0; i < resource->table->count; ++i) {
            FlareGroup *entry = (FlareGroup *)resource->table->items[i];
            if (entry) addFlareGroup(entry, flare);
        }
    } else if (group < resource->table->count) {
        FlareGroup *entry = (FlareGroup *)resource->table->items[group];
        if (entry) addFlareGroup(entry, flare);
    }
}

void addFlareGroup(const FlareGroup *group, FlareClass *flare) {
    for (int i = 0; i < group->count; ++i)
        flare->addElement(&group->elements[i]);
}
