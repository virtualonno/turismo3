#ifndef INCLUDE_GAME_CARICONMAKER_H
#define INCLUDE_GAME_CARICONMAKER_H

#ifdef __cplusplus
#include "core/race/game_object.h"

class RaceOrganization;
class Surface;
struct CarIconBuffer;
struct IconEntry;

struct IconGrid {
    int count, capacity;
    IconEntry **entries;
};

struct DrawListSource {
    int options[6];
    IconGrid *grid;
};

struct DrawList {
    int flags, count;
    CarIconBuffer *entries;
    DrawListSource *source;
    int threadId, frame;

    void setupLighting() __asm__("setupCarIconLighting__Fv");
};

void drawCarIcon(DrawList *list, int index, Surface *surface);

class CarIconMaker : public GameObject {
    int maxCount;
    CarIconBuffer *buffers;
    RaceOrganization *race;
    int threadId;
    int phase;

    void finish();

public:
    CarIconMaker(int count, CarIconBuffer *output, RaceOrganization *org);
    void run();
    virtual void draw(RenderContext *context);
    virtual void update();
};

#else
struct CarIconMaker {
    struct CarIconMaker_vtbl *vt;
    int maxCount;
    struct CarIconBuffer *buffers;
    struct RaceOrganization *race;
    int threadId;
    int phase;
};
#endif

#endif /* INCLUDE_GAME_CARICONMAKER_H */
