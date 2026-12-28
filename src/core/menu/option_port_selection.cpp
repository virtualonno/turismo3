#include "core/menu/option_port_actions.h"
#include "core/menu/page_action.h"
#include "gt3/edition.h"
#include "core/menu/operator_base.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#include "core/menu/smart_index_double_range.h"
#include "core/menu/operator_list.h"
#include "core/menu/button_cell_type.h"

#if GT3_SCREEN_POSITION_ADJUST
extern "C" void resetGarageStatusPal(void *status);
#else
void resetGarageOptionsAndSelection(unsigned int statusCopy);
#endif

static inline void resetStatusCopy(unsigned int statusCopy) {
#if GT3_SCREEN_POSITION_ADJUST
    resetGarageStatusPal(reinterpret_cast<void *>(statusCopy));
#else
    resetGarageOptionsAndSelection(statusCopy);
#endif
}

namespace gameAudio {
void stopPlayback();
}

namespace gt2k_menu {

// Unreferenced no-op hooks emitted ahead of the "commit" and "retrieve" option actions.
void emptyOptionStubA() {
}

// "commit" and "retrieve" have no work of their own: the option control copies the game
// status in and out around its input loop.
void commitOptions() {
}

void optionRetrieveHook() {
}

// Does nothing, like commitOptions.
void retrieveOptions() {
}

// Europe's reset is resetGarageStatusPal, which also applies the default picture position.
void setDefaultOptions(PortSelection *state) {
    resetStatusCopy(reinterpret_cast<unsigned int>(state->statusCopy));
}

void selectFirstPort(PortSelection *state) {
    state->port = 0;
#if GT3_REVISED_CONTROLLER_AXES
    // Japan offers no choice between two wheels, so its port actions leave the device type alone.
    state->deviceType = DeviceWheel;
#endif
}

void selectSecondPort(PortSelection *state) {
    state->port = 1;
#if GT3_REVISED_CONTROLLER_AXES
    state->deviceType = DeviceWheel;
#endif
}

#if GT3_REVISED_CONTROLLER_AXES

void selectFirstPortJaguar(PortSelection *state) {
    state->port = 0;
    state->deviceType = DeviceJaguarWheel;
}

void selectSecondPortJaguar(PortSelection *state) {
    state->port = 1;
    state->deviceType = DeviceJaguarWheel;
}

#endif

void stopMenuAudioPlayback() {
    gameAudio::stopPlayback();
}

// Actions of the option page, looked up by name.
PageAction g_optionActions[] = {
    PageAction("commit", commitOptions),
    PageAction("retrieve", retrieveOptions),
    PageAction("set_default", setDefaultOptions),
    PageAction("set_port_1", selectFirstPort),
#if GT3_REVISED_CONTROLLER_AXES
    PageAction("set_port_1_jaguar", selectFirstPortJaguar),
#endif
    PageAction("set_port_2", selectSecondPort),
#if GT3_REVISED_CONTROLLER_AXES
    PageAction("set_port_2_jaguar", selectSecondPortJaguar),
#endif
    PageAction("stop_music", stopMenuAudioPlayback),
};

int g_optionActionCount = sizeof(g_optionActions) / sizeof(g_optionActions[0]);

} // namespace gt2k_menu
