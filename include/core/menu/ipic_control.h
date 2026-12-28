#ifndef GT3_CORE_MENU_IPIC_CONTROL_H
#define GT3_CORE_MENU_IPIC_CONTROL_H

#if defined(__GNUG__) && defined(IPIC_CONTROL_SUPPRESS_VTABLE)
#pragma interface
#endif

#include "gt3/edition.h"

#include "core/menu/arcade_args.h"
#include "core/menu/car_preview_color_manager.h"
#include "core/menu/control_base.h"
#include "core/menu/ipic.h"
#include "core/menu/page_manager.h"
#include "core/menu/render_base.h"
#include "core/menu/smart_index.h"
#include "core/menu/smart_skip_index.h"

// Only the export menus read course pictures from an archive.
#if GT3_DUAL_MPEG_RPC
#define IPIC_SECOND_CAR_INIT(self) m_secondCar(self, true), m_movieArchive(0)
#else
#define IPIC_SECOND_CAR_INIT(self) m_secondCar(self, true)
#endif

namespace gt2k_menu {

class Item;
class MiniCursor;
class Rectangle;
struct ResourceChild;

// The arcade menu builds its car selections in place. smart_skip_index.cpp
// holds the same constructor out of line.
inline SmartCarIndex::SmartCarIndex(void *context, bool secondPlayer)
    : SmartSkipIndex(context), m_secondPlayer(secondPlayer) {}

// What the player picked on the first page; NoArcadeMode until then.
enum ArcadeMode {
    SingleRaceMode,
    CompulsoryMode,
    TimeAttackMode,
    TwoPlayerMode,
    GoodiesMode,
    GuestGarageMode,
    LinkMode,
    NoArcadeMode
};

enum ArcadeLevel { EasyLevel, NormalLevel, HardLevel, ProfessionalLevel };

class ArcadeRender : public RenderBase {
public:
    virtual void draw(RenderContext *context);
};

struct ArcadeIndicators {
    Item *autoOff, *autoOn, *manualOff, *manualOn;
    Item *driftOff, *driftOn, *racingOff, *racingOn;
};

// The arcade menu: its selections, and the items its pages have on screen.
class IpicControl : public ControlBase {
    ArcadeRender m_render;
    PageManager m_pages;
    void *m_loadBuffers[2];
    ArcadeArgs *m_args;
    CarPreviewColorManager m_firstPreview;
    CarPreviewColorManager m_secondPreview;
    SmartCourseIndex m_course;
    SmartIndexT<int> m_firstClass;
    SmartCarIndex m_firstCar;
    SmartIndexT<int> m_firstColor, m_firstHandling, m_firstTransmission, m_firstTires;
    SmartIndexT<int> m_secondClass;
    SmartCarIndex m_secondCar;
    SmartIndexT<int> m_secondColor, m_secondHandling, m_secondTransmission, m_secondTires;
#if GT3_DUAL_MPEG_RPC
    // The export discs preview courses and classes from a picture archive;
    // Japan loads each picture as a menu item instead.
    const void *m_movieArchive;
    Ipic m_picture;
#endif
    ArcadeMode m_mode;
    ArcadeLevel m_level;

    Rectangle *m_scrollTarget;
    Item *m_listPanel, *m_previous, *m_next;
    Item *m_arrow, *m_logo, *m_document;
    Item *m_pictureItem;
    Item *m_modeHeader, *m_courseHeader, *m_classHeader;
    ResourceChild *m_modeHeaderIds[4];
    ResourceChild *m_courseHeaderIds[6];
    ResourceChild *m_classHeaderIds[7];

    Item *m_courseMovie;
    Item *m_courseBar;
    MiniCursor *m_courseCursor;
    Item *m_lengthLabel, *m_map, *m_length, *m_area, *m_surface;
    Item *m_classMovie;
    Item *m_classBar;
    MiniCursor *m_classCursor;

    Item *m_carBar;
    float m_carPanelY;
    Item *m_firstHost, *m_firstModel;
    MiniCursor *m_firstCursor;
    Item *m_firstLabel, *m_firstColors, *m_firstChip, *m_firstDrive, *m_colorName;
    Item *m_firstPowerLabel, *m_firstTorqueLabel, *m_firstHandlingLabel, *m_firstSpeedLabel, *m_firstAccelerationLabel;
    Item *m_firstHandlingGauge, *m_firstSpeedGauge, *m_firstAccelerationGauge;
    Item *m_previewEffect;
    ArcadeIndicators m_firstIndicators;
    Item *m_overlay;
    int m_secondPanel; // cleared with the rest; no reader identified
    Item *m_secondHost, *m_secondModel;
    MiniCursor *m_secondCursor;
    Item *m_secondLabel, *m_secondColors, *m_secondChip, *m_secondDrive;
    Item *m_secondPowerLabel, *m_secondTorqueLabel, *m_secondHandlingLabel, *m_secondSpeedLabel, *m_secondAccelerationLabel;
    Item *m_secondHandlingGauge, *m_secondSpeedGauge, *m_secondAccelerationGauge;
    ArcadeIndicators m_secondIndicators;
    Item *m_trialPanels[14];
    int m_previewOnly;

    friend struct ArcadeUpdate;
    friend class ArcadeControl;
    friend int runArcadeLoop(unsigned char *control);

public:
    explicit IpicControl(ArcadeArgs *args);
    virtual ~IpicControl();
    virtual void onUpdate() __asm__("updatePage__Q29gt2k_menu12ArcadeUpdate");

    ArcadeMode mode() const { return m_mode; }
    ArcadeLevel level() const { return m_level; }
    void setLevel(ArcadeLevel level) { m_level = level; }
    void setCourseMovie(Item *movie) { m_courseMovie = movie; }
    void setClassMovie(Item *movie) { m_classMovie = movie; }
    void markIdleExpired() { m_idleExpired = 1; }
};

} // namespace gt2k_menu

#endif
