#define GT3_CONTROL_BASE_OUT_OF_LINE
#include "gt3/compiler.h"
#include "core/menu/control_base.h"
#include "core/menu/menu_lock.h"
#include "core/menu/page_manager.h"
#include "core/menu/render_base.h"
#include "core/system/control.h"
#include "core/system/control_registry.h"
#include "core/system/video_mode.h"

namespace gt2k_menu {

struct ControlBaseView {
    unsigned char pad00[0x134];
    Control pad;
    unsigned char pad1f8[0x26c - 0x1f8];
    int stateA;
    int stateB;
    int target;

    void setTarget(int t);
};

ControlBase::ControlBase() {
    m_field616 = 0;
    m_idleFrames = 0;
    m_idleExpired = 0;
    m_idleLimit = 0;
    m_field632 = 0;
    m_field636 = 0;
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

ee_u64 controlBaseReturnCode(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 644);
}

ee_u64 controlBaseNextState(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 640);
}

unsigned int incrementControlBaseTick(unsigned int param_0) {
    unsigned int val_1;
    int val_2;

    val_1 = param_0 + 620;
    val_2 = *(unsigned int *)(unsigned char *)val_1 + 1;
    *(unsigned int *)(unsigned char *)val_1 = val_2;
    return (ee_u64)val_2;
}

ee_u64 controlBaseTickCount(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 620);
}

namespace gt2k_menu {

void ControlBase::resetIdleFrames() {
    m_idleFrames = 0;
    m_idleExpired = 0;
}

void ControlBaseView::setTarget(int t) {
    target = t;
    stateA = 0;
    stateB = 0;
}

} // namespace gt2k_menu

ee_u64 controlBaseInputPtr(unsigned int param_0) {
    return (int)(param_0 + 308);
}

extern "C" void *identityPlayerPtr(void *player) {
    return player;
}
