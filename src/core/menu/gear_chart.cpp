#include "core/garage/garage_car_base_info.h"
#include "core/graphics/pgl.h"
#include "core/menu/gear_chart.h"
#include "core/menu/transitive_offsets.h"
#include "core/system/virtual_slot.h"
#include "core/menu/menu_vtable_slots.h"

void drawSlantedStrip(float x0, float y0, float z0, float x1, float y1, float z1, float width);
unsigned int findPageItemResourceTexture(unsigned int param_0, unsigned int param_1);
extern "C" void buildEntryCarEngineSpec(void *equipment, void *spec);
extern "C" void buildGearGraph__13CarEngineSpecP9GearGraph(CarEngineSpec *self, GearGraph *gears, void *condition);

__asm__(".comm __tiQ29gt2k_menu9GearChart,12,8");

extern "C" {
void destroyGearChartItemBase(void *obj, int flags) __asm__("_$_Q29gt2k_menu4Item");
void deleteGearChartObject(void *ptr) __asm__("__dl__Q29gt2k_menu6ObjectPv");
void *rtti_tf_MenuItem(void) __asm__("__tfQ29gt2k_menu4Item");
extern int rtti_ti_MenuItem[3] __asm__("__tiQ29gt2k_menu4Item");
extern int __ti14CarInformation[];
extern int rtti_ti_GearChart[3] __asm__("__tiQ29gt2k_menu9GearChart");

void slot___tfQ29gt2k_menu9GearChart() __asm__("__tfQ29gt2k_menu9GearChart");
void slot__$_Q29gt2k_menu9GearChart() __asm__("_$_Q29gt2k_menu9GearChart");
void slot_onUpdate__Q29gt2k_menu9GearChart() __asm__("onUpdate__Q29gt2k_menu9GearChart");
void slot_onDraw__Q29gt2k_menu9GearChart() __asm__("onDraw__Q29gt2k_menu9GearChart");
void slot_startItemScript__9gt2k_menuPQ29gt2k_menu4ItemPCv()
    __asm__("startItemScript__9gt2k_menuPQ29gt2k_menu4ItemPCv");
}

extern int operatorBaseType[2] __asm__("__tiQ29gt2k_menu8Operator");
extern int operatorCellTypeInfo[4] __asm__("__tiQ29gt2k_menut4Cell1ZQ29gt2k_menu14OperatorHolder");
extern int garageCarCellTypeInfo[] __asm__("__tiQ29gt2k_menut4Cell1Z9GarageCar");

// What follows the gear chart's class table: GearChart's type name, followed by orphaned header RTTI names
// and Slider thumb strings that live adjacent in retail .rodata.
struct GearChartTypeNames {
    char gearChart[24];
    char operatorList[32];
    char operatorHolderList[56];
    char operatorHolder[32];
    GarageCarBaseInfo operatorHolderBases[2];
    char operatorHolderCell[56];
    char garageCarList[16];
    char garageCarCellList[32];
    char garageCar[16];
    GarageCarBaseInfo garageCarBases[2];
    char garageCarCell[32];
    char menuOperator[24];
};

extern const GearChartTypeNames gearChartTypeNames;

extern "C" void *rtti_tf_GearChart(void) __asm__("__tfQ29gt2k_menu9GearChart");

extern const VirtualSlot gearChartVtable[] __asm__("_vt$Q29gt2k_menu9GearChart");
const VirtualSlot gearChartVtable[] __attribute__((aligned(8))) = {
    VIRTUAL_SLOT(__tfQ29gt2k_menu9GearChart),
    VIRTUAL_SLOT(_$_Q29gt2k_menu9GearChart),
    VIRTUAL_SLOT(onUpdate__Q29gt2k_menu9GearChart),
    VIRTUAL_SLOT(onDraw__Q29gt2k_menu9GearChart),
    VIRTUAL_SLOT(onEvent__Q29gt2k_menu6Object),
    VIRTUAL_SLOT(startItemScript__9gt2k_menuPQ29gt2k_menu4ItemPCv),
    VIRTUAL_SLOT(onScaleHook__Q29gt2k_menu5Image),
    VIRTUAL_SLOT(onStartHook__Q29gt2k_menu10Transitive),
    VIRTUAL_SLOT(onEndHook__Q29gt2k_menu10Transitive),
};

extern const GearChartTypeNames gearChartTypeNames = {
    "Q29gt2k_menu9GearChart",
    "Q29gt2k_menu12OperatorList",
    "Q29gt2k_menut4List1ZQ29gt2k_menu14OperatorHolder",
    "Q29gt2k_menu14OperatorHolder",
    { { operatorBaseType, 0x40000000 }, { operatorCellTypeInfo, 0x40000028 } },
    "Q29gt2k_menut4Cell1ZQ29gt2k_menu14OperatorHolder",
    "13GarageCarList",
    "Q29gt2k_menut4List1Z9GarageCar",
    "9GarageCar",
    { { garageCarCellTypeInfo, 0x40000000 }, { __ti14CarInformation, 0x40000010 } },
    "Q29gt2k_menut4Cell1Z9GarageCar",
    "Q29gt2k_menu8Operator"
};

namespace gt2k_menu {

void clipBoxCentered(float x, float y, float w, float h);
void restoreClip();

GearChart::GearChart(GearChartCarSpec *car, const ItemDef *def, const ItemTextureArg *tex)
    : Item(reinterpret_cast<int>(def), reinterpret_cast<int>(tex)) {
    m_car = car;
    for (int i = 0; i < 8; i++) {
        m_ratios[i] = (static_cast<float>(m_car->gearRatios[i]) / 1000.0f) *
                      (static_cast<float>(m_car->finalDrive) / 1000.0f);
        m_dirty[i] = GEAR_UNCHANGED;
    }
    buildEntryCarEngineSpec(m_car->specData, &m_engineSpec);
    buildGearGraph__13CarEngineSpecP9GearGraph(&m_engineSpec, &m_graph, 0);
}

void GearChart::onUpdate() {
    buildEntryCarEngineSpec(m_car->specData, &m_engineSpec);
    buildGearGraph__13CarEngineSpecP9GearGraph(&m_engineSpec, &m_graph, 0);
    int i;
    for (i = 0; i < 8; i++) {
        float ratio = (static_cast<float>(m_car->gearRatios[i]) / 1000.0f) *
                      (static_cast<float>(m_car->finalDrive) / 1000.0f);
        if (m_ratios[i] != ratio) {
            m_ratios[i] = ratio;
            m_dirty[i] = GEAR_CHANGED;
        } else {
            m_dirty[i] = GEAR_UNCHANGED;
        }
    }
    m_maxSpeed = 0.0f;
    for (i = 1; i <= m_graph.gearCount; i++) {
        float s = static_cast<float>(m_graph.endRpm[i]);
        if (m_maxSpeed < s) {
            m_maxSpeed = s;
        }
    }
}

void GearChart::onDraw() {
    Item::onDraw();
    int count = m_graph.gearCount;
    pglAlphaFunc(68, 1.0f);
    pglDisable(6);
    pglEnable(9);
    float x, y;
    reinterpret_cast<TransitiveWave4 *>(this)->getGlobalOffset(&x, &y);
    clipBoxCentered(x, y, m_scaleX, m_scaleY);
    x -= m_scaleX * 0.5f;
    y += m_scaleY * 0.5f;
    for (int gear = 1; gear <= count; ++gear) {
        float x0 = m_graph.startSpeed[gear];
        float y0 = m_graph.startRpm[gear];
        float x1 = m_graph.endSpeed[gear];
        float y1 = m_graph.endRpm[gear];
        float speedScale = m_scaleX / 97.22222f;
        float rpmScale = m_scaleY / m_maxSpeed;
        x0 *= speedScale;
        x1 *= speedScale;
        y0 *= rpmScale;
        y1 *= rpmScale;
        y0 = -y0;
        y1 = -y1;
        x0 += x;
        y0 += y;
        x1 += x;
        y1 += y;
        float width = !gear ? 8.0f : 4.0f;
        if (m_dirty[gear])
            pglColor(0x80004080);
        else if (gear)
            pglColor(0x8080ff80);
        else
            pglColor(0x8080c0ff);
        drawSlantedStrip(x0, y0, 0.0f, x1, y1, 0.0f, width);
    }
    restoreClip();
    pglEnable(6);
    pglDisable(9);
}

Item *createGearChart(void *owner, const PageResources *res, int, const ItemDef *def,
                      GearChartCarSpec *(*getSpec)(void *)) {
    const ItemTextureArg *tex = reinterpret_cast<const ItemTextureArg *>(
        findPageItemResourceTexture(reinterpret_cast<unsigned int>(res), reinterpret_cast<unsigned int>(def)));
    GearChartCarSpec *spec = getSpec(owner);
    if (!spec) {
        return 0;
    }
    GearChart *chart = new GearChart(spec, def, tex);
    return chart;
}

} // namespace gt2k_menu

extern "C" void *rtti_tf_GearChart(void) {
    if (!rtti_ti_GearChart[0]) {
        rtti_tf_MenuItem();
        __rtti_si(rtti_ti_GearChart, gearChartTypeNames.gearChart, rtti_ti_MenuItem);
    }
    return rtti_ti_GearChart;
}

extern "C" void destroyGearChart(void *chart, int flags) __asm__("_$_Q29gt2k_menu9GearChart");
extern "C" void destroyGearChart(void *chart, int flags) {
    destroyGearChartItemBase(chart, 0);
    if (flags & 1) {
        deleteGearChartObject(chart);
    }
}
