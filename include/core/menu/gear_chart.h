#ifndef GT3_CORE_MENU_GEAR_CHART_H
#define GT3_CORE_MENU_GEAR_CHART_H

#include "core/menu/object.h"
#include "core/menu/page_resources.h"
#include "core/race/engine_params.h"
#include "core/race/transmission.h"

#ifdef __GNUG__
#pragma interface
#endif

namespace gt2k_menu {

struct ItemDef;
struct ItemTextureArg;

struct GearChartCarSpec {
    unsigned char carHeader[16];
    unsigned char specData[256 - 16];
    int gearRatios[8];
    int finalDrive;
};

enum GearDirtyState {
    GEAR_UNCHANGED = 0,
    GEAR_CHANGED = 1
};

// Speed over engine speed, one strip for every gear. The gears changed last stand out.
class GearChart : public Item {
    GearChartCarSpec *m_car;
    CarEngineSpec m_engineSpec;
    GearGraph m_graph;
    GearDirtyState m_dirty[8];
    float m_ratios[8];
    float m_maxSpeed;

public:
    GearChart(GearChartCarSpec *car, const ItemDef *def, const ItemTextureArg *tex);
    virtual void onUpdate();
    virtual void onDraw();
};

} // namespace gt2k_menu

#endif
