#include <new>
#include "gt3/edition.h"
#include "core/hud/hud_colors.h"
#include "core/hud/hud_texture.h"
#include "core/graphics/pgl_matrix.h"
#include "core/graphics/model_resource.h"
#include "core/race/map_car.h"
#include "core/race/race_course.h"
#include "core/hud/race_display_types.h"
#include "core/system/unit_arena_64.h"
#include "core/race/race_camera_base.h"
#define CORE_HUD_RACE_MINIMAP_H
#include "core/hud/race_hud_types.h"
#undef CORE_HUD_RACE_MINIMAP_H
#define RACE_MINIMAP_INLINE_DTOR
#include "core/hud/race_minimap.h"

extern "C" {
int mapCarStatus(MapCar *map);
}
extern int raceStartupFlags[4];
void drawSizedHudTexture(HudTexEnv *texture, float x, float y, float w, float h, int alignX, int alignY);
void drawCenteredHudTexture(HudTexEnv *texture, float x, float y);

struct MinimapCourse {
    CourseData *data;
};

struct MapCarNode {
    unsigned char header[12];
    MapCarNode *next;
    int reserved;
    int carId;
    MapCar *car;
};

struct MapConductor {
    unsigned char header[24];
    MapCarNode *carList;
};

// The parts of the race that the map shows.
struct MapRace {
    unsigned char header[24];
    MapConductor *conductor;
    unsigned char state[56 - 28];
    MinimapCourse *course;
};

void CourseMap::relocate() {
    this->texEnv = (HudTexEnv *)((char *)this->texEnv + (unsigned int)this);
    relocateTexture(this->texEnv);
}

void CourseMap::worldToMap(float wx, float wz, float *outX, float *outY) {
    float *v = allocateHudVertices(1);
    float *res = allocateHudVertices(1);
    pglPushMatrix();
    pglLoadIdentity();
    scaleModel(this->scale, this->scale, 1.0f);
    pglRotateZ(this->angle);
    v[0] = wx - this->originX;
    v[1] = wz - this->originZ;
    v[2] = 0.0f;
    v[3] = 0.0f;
    projectParticle(res, v);
    pglPopMatrix();
    *outX = res[0];
    *outY = res[1];
}

RaceMiniMap::RaceMiniMap() {
    this->playerIcon = 0;
    this->enemyIcon = 0;
}

void RaceMiniMap::init(RaceDisplay *display) {
    this->playerIcon = displayTexture("1pcar_dot");
    this->enemyIcon = displayTexture("ecar_dot");
    CourseMap *cm = ((MapRace *)display)->course->data->map;
    this->courseMap = cm;
    this->scaleX = 1.0f;
    this->scaleY = 1.0f;
    const unsigned long *clamp = &cm->texEnv->tex->clamp;
    this->mapW = ((*clamp >> 14) & 0x3ff) + 1;
    this->mapH = ((*clamp >> 34) & 0x3ff) + 1;
}

void RaceMiniMap::drawMap(DisplayedRace *race, int playerCarId) {
    MapRace *map = reinterpret_cast<MapRace *>(race);
    if (!this->visible) {
        return;
    }
    pglPushMatrix();
    scaleModel(this->scaleX, this->scaleY, 1.0f);
    pglColor(HUD_WHITE);
    drawSizedHudTexture(this->courseMap->texEnv, (float)this->x, (float)this->y, (float)this->mapW, (float)this->mapH, this->alignX, this->alignY);
    if (this->alignX == 4 && raceStartupFlags[0] != 0) {
        translateModel(-320.0f * 0.33334f, 0.0f, 0.0f);
    }
    MapCarNode *node = map->conductor->carList;
    MapCarNode *playerNode = 0;
    while (node != 0) {
        if (node->carId == playerCarId) {
            playerNode = node;
        } else {
            this->drawCarIcon(node, this->enemyIcon);
        }
        node = node->next;
    }
    if (playerNode != 0) {
        this->drawCarIcon(playerNode, this->playerIcon);
    }
    pglPopMatrix();
}

void RaceMiniMap::drawCarIcon(MapCarNode *node, HudTexEnv *icon) {
    MapCar *car = node->car;
    pglColor(HUD_WHITE);
    switch (mapCarStatus(car)) {
    case 1:
    case 2:
        pglColor(0x40ffffffU);
        break;
    case 3:
        break;
    default:
        return;
    }
    float wx = car->positionX(0.0f);
    float wz = car->positionZ(0.0f);
    float mx, mz;
    this->courseMap->worldToMap(wx, wz, &mx, &mz);
    drawCenteredHudTexture(icon, (float)(this->x + (this->mapW >> 1)) + mx, (float)(this->y + (this->mapH >> 1)) + mz);
}
