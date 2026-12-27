#define GT3_MENU_CONTROL_OUT_OF_LINE
#include "core/menu/control_base.h"
#include "gt3/compiler.h"
#include "gt3/edition.h"

extern unsigned char steeringCurve[];

struct PairOffsetsView {
    unsigned char pad00[200];
    unsigned int first;
    unsigned int pad_0xcc;
    unsigned int second;
};

struct MenuControlState {
    char pad0[196];
    float steering;
    int up;
    int down;
    int left;
    int right;
    int decideMask;
    int decide;
    int cancel;
    int hardUp;
    int hardDown;
    int hardLeft;
    int hardRight;
};

static inline int menuControlPushed(Control *control, unsigned mask) {
    return (control->pressed() & mask) != 0;
}

static inline int menuControlHeld(Control *control, unsigned mask) {
    return (control->buttons() & mask) != 0;
}

namespace gt2k_menu {

MenuControl::MenuControl()
    : Control(),
      steering(0.0f),
      up(0),
      down(0),
      left(0),
      right(0),
      decideMask(64) {
    decide = 0;
    cancel = 0;
    hardUp = 0;
    hardDown = 0;
    hardLeft = 0;
    hardRight = 0;
    action = 0;
    heldY = 0;
    heldX = 0;
    direction = 0;
    directionPressed[0] = 0;
    directionPressed[1] = 0;
    directionPressed[2] = 0;
    directionPressed[3] = 0;
    directionPressed[4] = 0;
    directionPressed[5] = 0;
    directionPressed[6] = 0;
    directionPressed[7] = 0;
}

} // namespace gt2k_menu

int repeatHeldButton(Control *control, unsigned button, int delay, int rate) {
    int held = 0;
    if (button == 4) {
        held = control->pressure[5];
    } else if (button == 8) {
        held = control->pressure[4];
    } else if (button == 1) {
        held = control->pressure[6];
    } else if (button == 2) {
        held = control->pressure[7];
    }
    if (held >= 250) {
        rate = 1;
    }
    return control->repeat(button, delay, rate);
}

namespace gt2k_menu {

void MenuControl::updateActions() {
    if (buttons() & 1) --heldY;
    else if (buttons() & 2) ++heldY;
    else heldY = 0;
    if (buttons() & 4) --heldX;
    else if (buttons() & 8) ++heldX;
    else heldX = 0;

    int next;
    if (heldY < -4 && heldX < -4) next = 1;
    else if (heldY < -4 && heldX > 4) next = 2;
    else if (heldY > 4 && heldX < -4) next = 4;
    else if (heldY > 4 && heldX > 4) next = 8;
    else if (heldY < -4) next = 16;
    else if (heldY > 4) next = 32;
    else if (heldX < -4) next = 64;
    else if (heldX > 4) next = 128;
    else next = 0;
    int edges = next & ~direction;
    direction = next;
    directionPressed[0] = edges & 1;
    directionPressed[1] = (edges >> 1) & 1;
    directionPressed[2] = (edges >> 2) & 1;
    directionPressed[3] = (edges >> 3) & 1;
    directionPressed[4] = (edges >> 4) & 1;
    directionPressed[5] = (edges >> 5) & 1;
    directionPressed[6] = (edges >> 6) & 1;
    directionPressed[7] = (edges >> 7) & 1;
    if (direction & 1) direction |= 0x50;
    else if (direction & 2) direction |= 0x90;
    else if (direction & 4) direction |= 0x60;
    else if (direction & 8) direction |= 0xa0;
    else if (direction & 16) direction |= 3;
    else if (direction & 32) direction |= 12;
    else if (direction & 64) direction |= 5;
    else if (direction & 128) direction |= 10;

    up = down = left = right = l1 = r1 = l2 = r2 = decide = cancel = 0;
    hardUp = (unsigned)pressure[6] > 250;
    hardDown = (unsigned)pressure[7] > 250;
    hardLeft = (unsigned)pressure[5] > 250;
    hardRight = (unsigned)pressure[4] > 250;
    up = repeatHeldButton(this, 1, 30, 3);
    if (!up) down = repeatHeldButton(this, 2, 30, 3);
    else down = 0;
    if (up || down) return;
    left = repeatHeldButton(this, 4, 30, 3);
    if (!left) right = repeatHeldButton(this, 8, 30, 3);
    else right = 0;
    if (buttons() & 3) return;
    if (buttons() & 12) return;
    decide = menuControlPushed(this, decideMask);
    if (!decide) cancel = menuControlPushed(this, 128);
    else cancel = 0;
    if (decide) action = 64;
    else if (cancel) action = 128;
    else action = 0;
    l1 = repeat(0x2000, 30, 3);
    if (!l1) r1 = repeat(0x10000, 30, 3);
    else r1 = 0;
    if (menuControlHeld(this, 0x12000)) return;
    l2 = repeat(0x4000, 30, 3);
    if (!l2) r2 = repeat(0x20000, 30, 3);
    else r2 = 0;
    if (buttons() & 0x24000) return;
}

void MenuControl::finishFrame() {
    Control::finishFrame();
    unsigned mask = buttons() & 0xff;
    unsigned bank = current.banks[0];
    if (bank & 0x10) mask |= 0x200;
    if (bank & 0x20) mask |= 0x400;
    if (bank & 0x40) mask |= 0x800;
    if (bank & 0x80) mask |= 0x1000;
    if (bank & 4) mask |= 0x2000;
    if (bank & 1) mask |= 0x4000;
    if (bank & 0x200) mask |= 0x8000;
    if (bank & 8) mask |= 0x10000;
    if (bank & 2) mask |= 0x20000;
    if (bank & 0x400) mask |= 0x40000;
    current.buttons = mask;
    steering = (steeringCurve[(unsigned char)pressure[1]] - 128) * (1.0f / 128.0f);
    updateActions();
}

} // namespace gt2k_menu

ee_u64 menuControlSelectUpOrLeft(unsigned int param_0, ee_u64 param_1) {
    const PairOffsetsView *view = reinterpret_cast<const PairOffsetsView *>(param_0);
    if (param_1 == 0) {
        return (int)view->first;
    }
    return (int)view->second;
}

ee_u64 menuControlSelectDownOrRight(unsigned int param_0, ee_u64 param_1) {
    if (param_1 == 0) {
        return (int)*(unsigned int *)(unsigned char *)(param_0 + 204);
    }
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 212);
}

extern "C" int menuControlHasNavigationInput(MenuControlState *ctrl) {
    return ctrl->up || ctrl->down || ctrl->left || ctrl->right || ctrl->hardDown || ctrl->hardLeft;
}

ee_u64 menuControlDirPressedRight(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 304);
}

ee_u64 menuControlDirPressedLeft(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 300);
}

ee_u64 menuControlDirPressedDown(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 296);
}

ee_u64 menuControlDirPressedUp(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 292);
}

ee_u64 menuControlDirPressedDownRight(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 288);
}

ee_u64 menuControlDirPressedDownLeft(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 284);
}

ee_u64 menuControlDirPressedUpRight(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 280);
}

ee_u64 menuControlDirPressedUpLeft(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 276);
}

#if GT3_MENU_DECIDE_MASK_JP
void setMenuControlDecideMaskJp(unsigned int param_0, unsigned int param_1) {
    *(unsigned int *)(unsigned char *)(param_0 + 260) = param_1;
    return;
}
#elif GT3_MENU_DECIDE_MASK_EU
void setMenuControlDecideMaskEu(unsigned int param_0, unsigned int param_1) {
    *(unsigned int *)(unsigned char *)(param_0 + 260) = param_1;
    return;
}
#else
void setMenuControlDecideMask(unsigned int param_0, unsigned int param_1) {
    *(unsigned int *)(unsigned char *)(param_0 + 260) = param_1;
    return;
}
#endif

ee_u64 menuControlAction(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 256);
}

ee_u64 menuControlHardRight(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 252);
}

ee_u64 menuControlHardLeft(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 248);
}

ee_u64 menuControlHardDown(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 244);
}

ee_u64 menuControlHardUp(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 240);
}

ee_u64 menuControlCancel(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 236);
}

namespace gt2k_menu {

int MenuControl::isDecided() const {
    return decide;
}

} // namespace gt2k_menu

ee_u64 menuControlR2(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 228);
}

ee_u64 menuControlL2(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 224);
}

ee_u64 menuControlR1(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 220);
}

ee_u64 menuControlL1(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 216);
}

ee_u64 menuControlRight(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 212);
}

ee_u64 menuControlLeft(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 208);
}

ee_u64 menuControlDown(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 204);
}

ee_u64 menuControlUp(unsigned int param_0) {
    return (int)*(unsigned int *)(unsigned char *)(param_0 + 200);
}

float menuControlSteering(unsigned int param_0) {
    return *(float *)(unsigned char *)(param_0 + 196);
}
