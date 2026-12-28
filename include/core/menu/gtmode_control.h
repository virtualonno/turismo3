#ifndef GT3_CORE_MENU_GTMODE_CONTROL_H
#define GT3_CORE_MENU_GTMODE_CONTROL_H

#include "core/menu/control_base.h"
#include "core/menu/page_manager.h"
#include "core/menu/records_navigation.h"
#include "core/menu/render_base.h"
#include "core/menu/smart_index.h"

namespace gt2k_menu {

struct GtmodeRenderCtor : RenderBase {
    GtmodeRenderCtor();
    virtual void onRenderKey();
};

struct OilChangeCylinderFlags;

// The orders the garage list can be shown in.
enum GarageSort {
    SortDate,
    SortName,
    SortMaker,
    SortColor,
    SortPrice,
    SortDistance,
    SortPower,
    SortDrive,
    SortAspiration
};

class GtmodeControl : public ControlBase {
public:
    GtmodeRenderCtor m_render;
    PageManager m_pages;
    int m_titleState;
    bool m_returnToRoot;                   // leave the page for the title page
    int m_entryPage;                       // the title page's menu to start on
    bool m_enterMap;                       // leave the title page for the map
    int m_powerBefore;                     // of the car, before the part last fitted
    bool m_sortMode;                       // see sortMode()
    SmartIndexT<int> m_sortCaption;        // the heading that goes with the sort mode
    OilChangeCylinderFlags *m_oilCylinder; // drained by the oil change

    GtmodeControl();
    virtual void onUpdate();
};

// How the garage list is sorted. The constructor clears the word as a flag, and the order of its
// stores depends on that.
static inline GarageSort &gtmodeSortMode(GtmodeControl &control) {
    return reinterpret_cast<GarageSort &>(control.m_sortMode);
}

/* The GT mode menu from its title page to the event the player picks. */
struct EventMenuFlow : GtmodeControl {
    virtual void onFlowKey();
    void loadResources();
    void prepare();
    void runPage(const char *name);
    int runTitlePage(const char *name, int position);
    int selectEvent();
    void finish();
    void releaseResources();
    int run();
    void runTrade();
};

} // namespace gt2k_menu

#endif
