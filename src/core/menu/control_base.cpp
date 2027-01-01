#define GT3_CONTROL_BASE_OUT_OF_LINE
#include "core/menu/control_base.h"
#include "core/menu/menu_lock.h"
#include "core/menu/page_manager.h"
#include "core/menu/render_base.h"
#include "core/system/control.h"
#include "core/system/control_registry.h"
#include "core/system/video_mode.h"

namespace gt2k_menu {

struct ControlBaseView {
    MenuControl firstPad;
    MenuControl secondPad;
    int modeFlag;
    int idleFrames;
    int idleExpired;
    int idleLimit;
    int reservedState[2];
    int nextState;
    int returnCode;

    void setTarget(int limit);
};

ControlBase::ControlBase() {
    m_inputState = 0;
    m_idleFrames = 0;
    m_idleExpired = 0;
    m_idleLimit = 0;
    m_idleMode = 0;
    m_screenSaverFlag = 0;
    m_resultA = 0;
    m_resultB = 0;
}

ControlBase::~ControlBase() {
}

void ControlBase::registerControllers() {
    controlRegistry.add(&m_firstPad, 20);
    controlRegistry.add(&m_secondPad, 21);
    initMenuInputLock();
}

void ControlBase::unregisterControllers() {
    termMenuInputLock();
    controlRegistry.remove(&m_secondPad);
    controlRegistry.remove(&m_firstPad);
}

static inline unsigned held(Control *pad, unsigned mask) {
    return pad->buttons() & mask;
}

static inline unsigned pushed(Control *pad, unsigned mask) {
    return pad->pressed() & mask;
}

void ControlBase::handlePauseCombo(RenderBase *render) {
    if (held(&m_secondPad, 0x20000) && held(&m_secondPad, 0x4000) && held(&m_secondPad, 0x4) && pushed(&m_secondPad, 0x200)) {
        render->setPaused(1);
        setPageMode(1);
        for (;;) {
            if (!(held(&m_secondPad, 0x20000) && held(&m_secondPad, 0x4000) && held(&m_secondPad, 0x4) && pushed(&m_secondPad, 0x200))) {
                setPageMode(1);
                continue;
            }
            break;
        }
        setPageMode(1);
        render->setPaused(0);
    }
}

void ControlBase::updateScreenSaver(RenderBase *render) {
    const int limit = 30 * 60 * VideoFrameRate;
    if (m_idleFrames > limit) {
        render->setFadeMode(1, m_idleFrames != 0);
    } else {
        render->setFadeMode(0, 1);
    }
}

void ControlBase::onUpdate() {
    Control *pad = &m_firstPad;
    if (pad->buttons()) {
        m_idleFrames = 0;
    }
    setPageMode(1);
    ++m_idleFrames;
    if (m_idleLimit > 0 && m_idleFrames > m_idleLimit) {
        m_idleExpired = 1;
    }
}

} // namespace gt2k_menu

unsigned long controlBaseReturnCode(unsigned int control) {
    return reinterpret_cast<const gt2k_menu::ControlBaseView *>(control)->returnCode;
}

unsigned long controlBaseNextState(unsigned int control) {
    return reinterpret_cast<const gt2k_menu::ControlBaseView *>(control)->nextState;
}

unsigned int incrementControlBaseTick(unsigned int control) {
    gt2k_menu::ControlBaseView *view = reinterpret_cast<gt2k_menu::ControlBaseView *>(control);
    int next = view->idleFrames + 1;
    view->idleFrames = next;
    return (unsigned long)next;
}

unsigned long controlBaseTickCount(unsigned int control) {
    return reinterpret_cast<const gt2k_menu::ControlBaseView *>(control)->idleFrames;
}

namespace gt2k_menu {

void ControlBase::resetIdleFrames() {
    m_idleFrames = 0;
    m_idleExpired = 0;
}

void ControlBaseView::setTarget(int limit) {
    idleLimit = limit;
    idleFrames = 0;
    idleExpired = 0;
}

} // namespace gt2k_menu

unsigned long controlBaseInputPtr(unsigned int control) {
    return reinterpret_cast<int>(&reinterpret_cast<gt2k_menu::ControlBaseView *>(control)->secondPad);
}

extern "C" void *identityPlayerPtr(void *player) {
    return player;
}
