#pragma implementation "race_allocation.h"
#include "gt3/compiler.h"
#include "race_allocation.h"
#include "gt3/edition.h"
#include "core/race/dynamics_conductor.h"
#include "core/race/driving_input.h"
#include "core/race/race_entry.h"
#include "core/race/race_input.h"
#include "core/garage/garage_records.h"
#include "core/menu/records_menu_arg.h"
#include "core/system/virtual_slot.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#include "core/system/unit_arena_64.h"
#include "core/race/race_camera_base.h"
#include <new>
#define GT3_EMIT_RACE_INPUT_RTTI
#include "game/RaceInput.h"

extern unsigned long resetGhostRecordSlot(unsigned int slot);
void copyGhostFrames(GhostRecordSlot *out, GhostRecordSlot *in);
void resetSolitaireReplayBuffer(void *, int);
void loadSolitaireReplayBuffer(void *buffer, const void *dest, int);
void saveSolitaireReplayBuffer(void *, void *, int);

extern "C" {
void attachGhostSlot(GhostRecordSlot *slot, unsigned index);
}

struct ControllerMap {
    int header[14];
    int axes[1];
};

struct AssignedInput : DrivingInput {
    virtual StatusGrid *assignments();
    ControllerMap *map() { return reinterpret_cast<ControllerMap *>(this); }
};

struct MappedDrivingInput : DrivingInput {
    virtual StatusGrid *buttonMap();
    void mapButtons();
};

void captureDrivingInput(AssignedInput *input, ControllerSample *sample)
    __asm__("captureDrivingInput__FP10GhostEntryP10GhostInput");
void filterDrivingInput(GhostEntry *, GhostInput *);
int scaleControllerAxis(int code, int value, int range);
extern unsigned char steeringCurve[256];

static inline gt2k_game::SoundConfig *getVibrationFlags() {
    return &gt2k_game::getGameStatus()->soundConfig;
}

static inline unsigned long long modeGroup(const Control *c) {
    return (unsigned long long)(*(const unsigned char *)&c->mode) >> 5;
}

static inline int scalePressure(int value, int range) {
    int pressure = (value & 255) << 1;
    if (pressure > 255) {
        pressure = 256;
    }
    pressure = pressure * 100 / range;
    if (pressure > 255) {
        pressure = 256;
    }
    return pressure;
}

RaceInputHeader::RaceInputHeader() : replay() {
    input[3] = 0;
    input[6] = 1;
    input[4] = 0;
    input[5] = 0;
    input[7] = 0;
    input[8] = 0;
    input[0] = 0;
    input[1] = 0;
    input[2] = 0;
}

RaceInputHeader::RaceInputHeader(int mode) : replay() {
    input[6] = mode;
    input[3] = 0;
    input[5] = 0;
    input[7] = 0;
    input[0] = 0;
    input[1] = 0;
}

RaceInputHeader::~RaceInputHeader() {
}

void setGhostLock(GhostEntry *entry, int locked) {
    entry->locked = locked;
    entry->recordData.locked = locked != 0;
}

void resetActiveGhost(GhostEntry *entry) {
    if (entry->activeRecord)
        resetGhostRecordSlot((unsigned)entry->activeRecord);
}

#if GT3_EXTENDED_PHYSICS
int GhostEntry::invalid() {
    if (!activeRecord) {
        return 0;
    }
    return activeRecord->buffer.invalid;
}
#endif

void GhostEntry::update(void *input) {
    if (activeRecord) {
        activeRecord->buffer.update(input);
    }
}

void GhostEntry::finish() {
    if (activeRecord) {
        activeRecord->buffer.finish();
    }
}

void GhostEntry::saveBest() {
    if (bestRecord && activeRecord && !locked) {
        copyGhostFrames(bestRecord, activeRecord);
    }
}

void sampleGhostInput(GhostEntry *entry, GhostInput *input) {
    input->clear();
    if (!entry->enabled) return;
    if (entry->locked && entry->locked != 3) {
        if (!entry->activeFlag) entry->recordData.buffer.read(input);
    } else {
        captureDrivingInput(reinterpret_cast<AssignedInput *>(entry),
                            reinterpret_cast<ControllerSample *>(input));
        filterDrivingInput(entry, input);
        entry->recordData.buffer.update(input);
    }
}

void readDrivingInput(unsigned int rawInput, void *data) {
    DrivingInput *input = (DrivingInput *)rawInput;
    unsigned char *bytes = (unsigned char *)data;
    if (!input->active)
        return;
    if (input->paused)
        return;
    if (input->rumbleEnabled) {
        int m0 = bytes[0];
        int m1 = bytes[1];
        if (m0 < 0) m0 = -m0;
        if (m1 < 0) m1 = -m1;
        if (m0 > 255) m0 = 255;
        if (m1 > 255) m1 = 255;
        input->setMotor(0, m0);
        input->setMotor(1, m1);
    }
    if (!input->playerSlot ? getVibrationFlags()->vibrationPort0 : getVibrationFlags()->vibrationPort1) {
        if (modeGroup(input))
            input->setMotor(2, bytes[2]);
    }
}

struct ButtonAssignment { int column, mask; };
ButtonAssignment controllerButtons[8] = {
    {1, 0x0400}, {2, 0x0800}, {3, 0x2000}, {4, 0x1000},
    {5, 0x4000}, {6, 0x8000}, {7, 0x10000}, {8, 0x20000}
};

int collectActionButtons(StatusGrid *grid, int page, int row, int buttons) {
    int result = 0;
    if (buttons & 0x8000) result |= 256;
    if (buttons & 0x2000) result |= 512;
    for (int i = 0; i < 8; ++i) {
        if (buttons & grid->firstCode(page, row, controllerButtons[i].column)) result |= controllerButtons[i].mask;
    }
    if (buttons == 0x8013) result |= 0x20000000;
    return result;
}

int collectControllerButtons(StatusGrid *grid, int page, int row, int buttons) {
    int result = 0;
    ButtonAssignment *p = controllerButtons;
    for (int i = 0; i < 8; ++i, ++p) {
        int code = grid->firstCode(page, row, p->column);
        if (code != -1 && (buttons & code)) result |= p->mask;
    }
    return result;
}

void *raceInputStatus() {
    return (char *)gt2k_game::getGameStatus() + 0x30570;
}

void MappedDrivingInput::mapButtons() {
    int page = 0;
    Control::finishFrame();
    StatusGrid *grid = buttonMap();
    int row = playerSlot;
    int bank = current.banks[0];
    int state = buttons() & 255;
    int type = mode & 31;
    int group = (mode >> 5) & 7;
    int menu = paused;
    if (previousPaused != paused) {
        previousPaused = paused;
        current.mask = 0;
    }
    switch (type) {
    case 0:
        break;
    case 31:
        bank = current.banks[1];
        break;
    case 5:
    case 7:
    case 8:
        page = 1;
        // Fall through to the shared action mapping.
    default:
        state |= collectActionButtons(grid, page, row, bank);
        if (menu >= 4) {
            bank = current.banks[1];
            break;
        }
        if (menu > 0) {
            if (bank & 0x1000) state |= 0x100000;
            if (bank & 0x4000) state |= 0x200000;
            if (bank & 0x8000) state |= 0x80000;
            if (bank & 0x2000) state |= 0x40000;
            if (bank & 0x40) {
                state |= 0x400000;
                state |= 0x2000000;
            }
            if (bank & 0x20) state |= 0x4000000;
            if (bank & 4) state |= 0x10000000;
            if (bank & 8) state |= 0x8000000;
        }
        bank = current.banks[1];
        break;
    }
    switch (group) {
    case 1:
        state |= collectControllerButtons(grid, 2, row, bank);
        if (menu >= 4) break;
        if (menu > 0) {
            if (bank & 1) state |= 0x100000;
            if (bank & 8) state |= 0x200000;
            if (bank & 2) state |= 0x400000;
        }
        break;
    // The Japanese release fixes the button layout of these two device groups;
    // later releases use the configurable grid and remap the second.
    case 3:
#if GT3_REVISED_CONTROLLER_AXES
        state |= collectControllerButtons(grid, 3, row, bank);
        if (menu >= 4) break;
        if (menu > 0) {
            if (bank & 1) state |= 0x100000;
            if (bank & 8) state |= 0x200000;
            if (bank & 2) state |= 0x400000;
        }
#else
        if (bank & 0x20000) state |= 0x1000;
        if (bank & 0x4000) state |= 0x2000;
        if (bank & 0x8000) state |= 0x20000;
        if (bank & 0x10000) state |= 0x10000;
        if (bank & 8) state |= 0x4000;
        if (bank & 1) state |= 0x8000;
#endif
        break;
    case 2:
#if GT3_REVISED_CONTROLLER_AXES
        if (bank & 5) state |= 0x8000;
        if (bank & 0x28) state |= 0x4000;
        if (bank & 0x3c0) state |= 0x1000;
        if (bank & 0x3c00) state |= 0x2000;
        if (bank & 0x8000) state |= 0x10000;
#else
        if (bank & 0x201) state |= 0x8000;
        if (bank & 0x108) state |= 0x4000;
        if (bank & 0x3c000) state |= 0x1000;
        if (bank & 0x10) state |= 0x2000;
        if (bank & 0x3c00)
            state |= (bank & 0x3c00) == 0x2400 ? 0x20000 : 0x10000;
#endif
        break;
    }
    current.buttons = state;
}

void digitalSteering(ControllerSample *sample, int buttons) {
    sample->mode = 0;
    sample->flags &= ~1;
    if (!(buttons & 0x100)) {
        if (buttons & 0x200) sample->steering = -2;
        else sample->steering = 0;
    } else sample->steering = 2;
}

void triggerPedals(ControllerMap *map, ControllerSample *sample) {
    int accelerate = scalePressure(map->axes[5], 60);
    int brake = scalePressure(map->axes[4], 60);
    if (accelerate == 0 && brake == 0) {
        sample->flags &= ~1;
        sample->mode = 0;
        sample->steering = 0;
    } else {
        sample->flags |= 1;
        sample->mode = 3;
        sample->steering = (accelerate - brake) * 16;
        sample->reserved = (accelerate < brake ? brake : accelerate) * 16;
    }
}

void analogSteering(ControllerMap *map, ControllerSample *sample, StatusGrid *grid, int page, int row) {
    if (!sample->steering) {
        int code = grid->secondCode(page, row, 0);
        if (code >= 0) {
            int value = steeringCurve[map->axes[code] & 255];
            sample->flags |= 1;
            sample->mode = 2;
            sample->steering = (256 - value * 2) * 16;
        }
    }
}

void digitalPedals(ControllerSample *sample, int buttons) {
    if (buttons & 0x400) {
        sample->pedals[0] = 1;
        sample->flags &= ~2;
    }
    if (buttons & 0x800) {
        sample->pedals[1] = 1;
        sample->flags &= ~4;
    }
    if (buttons & 0x1000) {
        sample->pedals[3] = 1;
        sample->flags &= ~16;
    }
    if (buttons & 0x2000) {
        sample->pedals[2] = 1;
        sample->flags &= ~8;
    }
    sample->shift = buttons & 0x8000 ? -1 : (buttons >> 14) & 1;
}

int scaleControllerAxis(int code, int value, int range) {
    switch (code & 255) {
    case 0:
    case 1:
    case 2:
    case 3:
        value = steeringCurve[value & 255];
        switch (code & 0x300) {
        case 0x100:
            value = (128 - value) * 2;
            if (value < 0) value = 0;
            break;
        case 0x200:
            value = (value - 128) * 2;
            if (value < 0) value = 0;
            break;
        }
        break;
    default:
        value = scalePressure(value, range);
        break;
    }
    return value;
}

void analogPedals(ControllerMap *map, ControllerSample *sample, StatusGrid *grid, int page, int row) {
    int code = grid->secondCode(page, row, 1);
    if (code >= 0) {
        int value = map->axes[code & 255];
        sample->flags |= 2;
        sample->pedals[0] = scaleControllerAxis(code, value, 100) * 16;
    }
    code = grid->secondCode(page, row, 2);
    if (code >= 0) {
        int value = map->axes[code & 255];
        sample->flags |= 4;
        sample->pedals[1] = scaleControllerAxis(code, value, 100) * 16;
    }
    code = grid->secondCode(page, row, 4);
    if (code >= 0) {
        int value = map->axes[code & 255];
        sample->flags |= 16;
        sample->pedals[3] = scaleControllerAxis(code, value, 100) * 16;
    }
    code = grid->secondCode(page, row, 3);
    if (code >= 0) {
        int value = map->axes[code & 255];
        sample->flags |= 8;
        sample->pedals[2] = scaleControllerAxis(code, value, 100) * 16;
    }
}

void pressurePedals(ControllerMap *map, ControllerSample *sample, StatusGrid *grid, int page, int row) {
    int code = grid->thirdCode(page, row, 1);
    if (code >= 0) {
        int value = map->axes[code & 255];
        sample->flags |= 2;
        sample->pedals[0] = scaleControllerAxis(code, value, 35) * 16;
    }
    code = grid->thirdCode(page, row, 2);
    if (code >= 0) {
        int value = map->axes[code & 255];
        sample->flags |= 4;
        sample->pedals[1] = scaleControllerAxis(code, value, 65) * 16;
    }
    code = grid->thirdCode(page, row, 4);
    if (code >= 0) {
        int value = map->axes[code & 255];
        sample->flags |= 16;
        sample->pedals[3] = scaleControllerAxis(code, value, 20) * 16;
    }
    code = grid->thirdCode(page, row, 3);
    if (code >= 0) {
        int value = map->axes[code & 255];
        sample->flags |= 8;
        sample->pedals[2] = scaleControllerAxis(code, value, 35) * 16;
    }
}

int shiftButton(ControllerMap *map, StatusGrid *grid, int page, int row, int button) {
    int code = grid->secondCode(page, row, button);
    if (code >= 0)
        return scaleControllerAxis(code, map->axes[code & 255], 100) * 16 >= 2048;
    return 0;
}

void analogShift(ControllerMap *map, ControllerSample *sample, StatusGrid *grid, int page, int row) {
    int shift = 0;
    if (shiftButton(map, grid, page, row, 5)) ++shift;
    if (shiftButton(map, grid, page, row, 6)) --shift;
    if (shift) sample->shift = shift;
}

// Turns the pad state into steering and pedals, by the kind of controller in use.
void captureDrivingInput(AssignedInput *input, ControllerSample *sample) {
    StatusGrid *grid = input->assignments();
    int row = input->playerSlot;
    int buttons = input->buttons();
    switch (input->mode & 31) {
    case 4:
        digitalPedals(sample, buttons);
        digitalSteering(sample, buttons);
        break;
    case 5:
    case 7:
        digitalPedals(sample, buttons);
        digitalSteering(sample, buttons);
        analogSteering(input->map(), sample, grid, 1, row);
        analogPedals(input->map(), sample, grid, 1, row);
        analogShift(input->map(), sample, grid, 1, row);
        break;
    case 8:
        digitalPedals(sample, buttons);
        triggerPedals(input->map(), sample);
        analogSteering(input->map(), sample, grid, 1, row);
        pressurePedals(input->map(), sample, grid, 1, row);
        analogShift(input->map(), sample, grid, 1, row);
        break;
    }
}

int combinedPedalInput(int first, int second) {
    int value = (255 - second - first) * 2;
    if (value >= 256)
        value = 256;
    return value;
}

void filterDrivingInput(GhostEntry *entry, GhostInput *out) {
    Control *ctrl = &entry->control;
    ControllerSample *sample = (ControllerSample *)out;
    unsigned buttons = ctrl->buttons();
    int mode = ctrl->mode;
    int type = (mode >> 5) & 7;
    int base = (mode & 0x1f) ? 16 : 0;
    if (type >= 4 || type == 0)
        return;
    digitalPedals(sample, buttons);
    int steer = (-(ctrl->analog(base)) + 512) * 9;
    if (steer < -4096)
        steer = -4096;
    else if (steer > 4096)
        steer = 4096;
    sample->mode = 4;
    sample->flags |= 1;
    sample->steering = steer;

    int throttle = combinedPedalInput(ctrl->analog(base | 1), 75);
    if (throttle > 0) {
        sample->pedals[0] = throttle << 4;
        sample->flags |= 2;
    }
    int brake = combinedPedalInput(ctrl->analog(base | 2), 80);
    if (brake > 0) {
        sample->pedals[1] = brake << 4;
        sample->flags |= 4;
    }
}

RaceInputHeader defaultRaceInput(0);

#define REPLAY_LIFETIME_OWNER
#include "race_allocation.h"

extern "C" {
void slot_raceInputTypeInfo(void) __asm__("__tf9RaceInput");
void slot_destroyRaceInputHeader(void) __asm__("_$_15RaceInputHeader");
void slot_controlPoll(void) __asm__("poll__7Control");
void slot_controlSample(void) __asm__("sample__7Control");
void slot_controlStatus(void) __asm__("status__7Control");
void slot_controlButtons(void) __asm__("buttons__7Control");
void slot_controlPressed(void) __asm__("pressed__7Control");
void slot_controlReleased(void) __asm__("released__7Control");
void slot_controlAnalog(void) __asm__("analog__7Controli");
void slot_controlBeginFrame(void) __asm__("beginFrame__7Control");
void slot_mapButtons(void) __asm__("mapButtons__18MappedDrivingInput");
void slot_raceInputStatus(void) __asm__("raceInputStatus__Fv");
}

#define RI_VSLOT(fn) { 0, 0, reinterpret_cast<void (*)()>(&fn) }

extern const VirtualSlot raceInputHeaderVtable[12] __asm__("_vt$15RaceInputHeader") = {
    RI_VSLOT(slot_raceInputTypeInfo),
    RI_VSLOT(slot_destroyRaceInputHeader),
    RI_VSLOT(slot_controlPoll),
    RI_VSLOT(slot_controlSample),
    RI_VSLOT(slot_controlStatus),
    RI_VSLOT(slot_controlButtons),
    RI_VSLOT(slot_controlPressed),
    RI_VSLOT(slot_controlReleased),
    RI_VSLOT(slot_controlAnalog),
    RI_VSLOT(slot_controlBeginFrame),
    RI_VSLOT(slot_mapButtons),
    RI_VSLOT(slot_raceInputStatus),
};
