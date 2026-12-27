#ifndef GT3_CORE_MENU_SELECTION_WIDGETS_H
#define GT3_CORE_MENU_SELECTION_WIDGETS_H

#include "core/menu/scroll_arrows.h"
#include "core/menu/driving_options.h"

namespace gt2k_menu {

class Item;

class SelectionWidgets : public ScrollArrows {
protected:
    Item *controls[3];
    char layout[0x58];
    Item *courseDetails[7];
    char courseLayout[4];
    Item *classLabels[2];
    ScrollTarget *carPanel;
    float carPanelY;
    Item *carPanels[4];
    Item *specifications[13];
    DrivingIndicators indicators;
    Item *colorSelection;
    char carLayout[0x60];
    Item *trialPanels[14];
public:
    void clearClasses();
    void clearCourses();
    const char *courseVariantName(const char *base) const;
    void clearCars();
    void positionCarPanel(unsigned int page);
    void clearTimeTrial();
    void createTimeTrialSpecs();
    void createTimeTrialRecords();
    void updateTimeTrial();
};

} // namespace gt2k_menu

#endif
