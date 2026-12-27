#include "core/graphics/model_layout.h"

template <class T>
static inline void rebaseModelPointer(T *&ptr, unsigned delta) {
    ptr = reinterpret_cast<T *>(reinterpret_cast<char *>(ptr) + delta);
}

void relocateModelLayout(ModelLayout *layout) {
    unsigned delta = (unsigned)layout - layout->base;
    layout->base = (unsigned)layout;
    if (!delta) return;
    if (layout->headCount) rebaseModelPointer(layout->headLights, delta);
    if (layout->tailCount) rebaseModelPointer(layout->tailLights, delta);
    if (layout->brakeCount) rebaseModelPointer(layout->brakeLights, delta);
    if (layout->sparkCount) rebaseModelPointer(layout->sparkPoints, delta);
    if (layout->sections[0].count) layout->sections[0].data += delta;
    if (layout->sections[1].count) layout->sections[1].data += delta;
    if (layout->tires) rebaseModelPointer(layout->tires, delta);
}

int selectModelTire(ModelLayout *layout, int setting, int mode) {
    if (!layout->tires) return layout->defaultTire;
    int index;
    switch (setting) {
    case 56: index = 0; break;
    case 57: index = 1; break;
    case 59: index = 2; break;
    case 61: index = 3; break;
    case 63: index = 4; break;
    case 64: index = 5; break;
    case 65: index = 6; break;
    case 66: index = 7; break;
    default: return layout->defaultTire;
    }
    // A nonzero mode selects the second half of the table.
    if (mode) index += 8;
    return layout->tires->files[index];
}
