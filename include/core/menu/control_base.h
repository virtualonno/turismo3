#ifndef GT3_CORE_MENU_CONTROL_BASE_H
#define GT3_CORE_MENU_CONTROL_BASE_H

#include "core/system/control.h"

namespace gt2k_menu {

class MenuControl : public Control {
public:
    float steering;
    int up, down, left, right;
    int l1, r1, l2, r2;
    int decide, cancel;
    int hardUp, hardDown, hardLeft, hardRight;
    int action;
    int decideMask;
    int heldY, heldX, direction;
    int directionPressed[8];

    MenuControl();
#ifdef GT3_MENU_CONTROL_OUT_OF_LINE
    int isDecided() const;
#else
    int isDecided() const { return decide; }
#endif
    void updateActions();
    virtual void finishFrame();
};

class PageManager;
class RenderBase;

class ControlBase {
protected:
    MenuControl m_firstPad;
    MenuControl m_secondPad;
    int m_inputState;
    int m_idleFrames;
    bool m_idleExpired;
    int m_idleLimit;
    int m_idleMode;
    int m_screenSaverFlag;
    int m_resultA;
    int m_resultB;

public:
    ControlBase();
    virtual ~ControlBase();

    void registerControllers();
    void unregisterControllers();
    void handlePauseCombo(RenderBase *render);
    void updateScreenSaver(RenderBase *render);

    virtual void onUpdate();

#ifdef GT3_CONTROL_BASE_OUT_OF_LINE
    void resetIdleFrames();
#else
    MenuControl *getPad0() { return &m_firstPad; }
    MenuControl *getPad1() { return &m_secondPad; }
    void resetIdleFrames() {
        m_idleFrames = 0;
        m_idleExpired = 0;
    }
#endif
};

} // namespace gt2k_menu

#endif
