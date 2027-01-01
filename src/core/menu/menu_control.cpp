#define GT3_MENU_CONTROL_OUT_OF_LINE
#include "core/menu/control_base.h"
#include "gt3/edition.h"

extern unsigned char steeringCurve[];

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

unsigned long menuControlSelectUpOrLeft(unsigned int input, unsigned long horizontal) {
    const gt2k_menu::MenuControl *ctrl = reinterpret_cast<const gt2k_menu::MenuControl *>(input);
    if (horizontal == 0) {
        return ctrl->up;
    }
    return ctrl->left;
}

unsigned long menuControlSelectDownOrRight(unsigned int input, unsigned long horizontal) {
    const gt2k_menu::MenuControl *ctrl = reinterpret_cast<const gt2k_menu::MenuControl *>(input);
    if (horizontal == 0) {
        return ctrl->down;
    }
    return ctrl->right;
}

extern "C" int menuControlHasNavigationInput(gt2k_menu::MenuControl *ctrl) {
    return ctrl->up || ctrl->down || ctrl->left || ctrl->right || ctrl->decide || ctrl->cancel;
}

unsigned long menuControlDirPressedRight(unsigned int control) {
    return reinterpret_cast<const gt2k_menu::MenuControl *>(control)->directionPressed[7];
}

unsigned long menuControlDirPressedLeft(unsigned int control) {
    return reinterpret_cast<const gt2k_menu::MenuControl *>(control)->directionPressed[6];
}

unsigned long menuControlDirPressedDown(unsigned int control) {
    return reinterpret_cast<const gt2k_menu::MenuControl *>(control)->directionPressed[5];
}

unsigned long menuControlDirPressedUp(unsigned int control) {
    return reinterpret_cast<const gt2k_menu::MenuControl *>(control)->directionPressed[4];
}

unsigned long menuControlDirPressedDownRight(unsigned int control) {
    return reinterpret_cast<const gt2k_menu::MenuControl *>(control)->directionPressed[3];
}

unsigned long menuControlDirPressedDownLeft(unsigned int control) {
    return reinterpret_cast<const gt2k_menu::MenuControl *>(control)->directionPressed[2];
}

unsigned long menuControlDirPressedUpRight(unsigned int control) {
    return reinterpret_cast<const gt2k_menu::MenuControl *>(control)->directionPressed[1];
}

unsigned long menuControlDirPressedUpLeft(unsigned int control) {
    return reinterpret_cast<const gt2k_menu::MenuControl *>(control)->directionPressed[0];
}

#if GT3_MENU_DECIDE_MASK_JP
void setMenuControlDecideMaskJp(unsigned int control, unsigned int mask) {
    reinterpret_cast<gt2k_menu::MenuControl *>(control)->decideMask = mask;
    return;
}
#elif GT3_MENU_DECIDE_MASK_EU
void setMenuControlDecideMaskEu(unsigned int control, unsigned int mask) {
    reinterpret_cast<gt2k_menu::MenuControl *>(control)->decideMask = mask;
    return;
}
#else
void setMenuControlDecideMask(unsigned int control, unsigned int mask) {
    reinterpret_cast<gt2k_menu::MenuControl *>(control)->decideMask = mask;
    return;
}
#endif

unsigned long menuControlAction(unsigned int control) {
    return reinterpret_cast<const gt2k_menu::MenuControl *>(control)->action;
}

unsigned long menuControlHardRight(unsigned int control) {
    return reinterpret_cast<const gt2k_menu::MenuControl *>(control)->hardRight;
}

unsigned long menuControlHardLeft(unsigned int control) {
    return reinterpret_cast<const gt2k_menu::MenuControl *>(control)->hardLeft;
}

unsigned long menuControlHardDown(unsigned int control) {
    return reinterpret_cast<const gt2k_menu::MenuControl *>(control)->hardDown;
}

unsigned long menuControlHardUp(unsigned int control) {
    return reinterpret_cast<const gt2k_menu::MenuControl *>(control)->hardUp;
}

unsigned long menuControlCancel(unsigned int control) {
    return reinterpret_cast<const gt2k_menu::MenuControl *>(control)->cancel;
}

namespace gt2k_menu {

int MenuControl::isDecided() const {
    return decide;
}

} // namespace gt2k_menu

unsigned long menuControlR2(unsigned int control) {
    return reinterpret_cast<const gt2k_menu::MenuControl *>(control)->r2;
}

unsigned long menuControlL2(unsigned int control) {
    return reinterpret_cast<const gt2k_menu::MenuControl *>(control)->l2;
}

unsigned long menuControlR1(unsigned int control) {
    return reinterpret_cast<const gt2k_menu::MenuControl *>(control)->r1;
}

unsigned long menuControlL1(unsigned int control) {
    return reinterpret_cast<const gt2k_menu::MenuControl *>(control)->l1;
}

unsigned long menuControlRight(unsigned int control) {
    return reinterpret_cast<const gt2k_menu::MenuControl *>(control)->right;
}

unsigned long menuControlLeft(unsigned int control) {
    return reinterpret_cast<const gt2k_menu::MenuControl *>(control)->left;
}

unsigned long menuControlDown(unsigned int control) {
    return reinterpret_cast<const gt2k_menu::MenuControl *>(control)->down;
}

unsigned long menuControlUp(unsigned int control) {
    return reinterpret_cast<const gt2k_menu::MenuControl *>(control)->up;
}

float menuControlSteering(unsigned int control) {
    return reinterpret_cast<const gt2k_menu::MenuControl *>(control)->steering;
}
