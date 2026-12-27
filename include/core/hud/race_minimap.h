#ifndef CORE_HUD_RACE_MINIMAP_H
#define CORE_HUD_RACE_MINIMAP_H

#if defined(__GNUG__) && !defined(RACE_MINIMAP_INLINE_DTOR)
#pragma interface
#endif

#include "core/hud/race_display_object.h"

struct HudTexEnv;
struct DisplayedRace;
struct MapCarNode;

// The picture of a course, with the turn and scale that take a place on the course to it.
class CourseMap {
public:
    unsigned char header[24];
    float originX;
    float originZ;
    float scale;
    float angle;
    HudTexEnv *texEnv;

    void relocate();
    void worldToMap(float wx, float wz, float *outX, float *outY);
};

class RaceMiniMap : public RaceDisplayObjectBase {
public:
    float scaleX;
    float scaleY;
    short mapW;
    short mapH;
    CourseMap *courseMap;
    HudTexEnv *playerIcon;
    HudTexEnv *enemyIcon;

    RaceMiniMap();
#ifdef RACE_MINIMAP_INLINE_DTOR
    virtual ~RaceMiniMap() {}
#else
    virtual ~RaceMiniMap();
#endif

    // Takes the race, whatever its type says.
    void init(RaceDisplay *display);
    void drawMap(DisplayedRace *race, int playerCarId) __asm__("drawMap__11RaceMiniMapPvi");
    void drawCarIcon(MapCarNode *node, HudTexEnv *icon) __asm__("drawCarIcon__11RaceMiniMapPvT1");
};

#endif
