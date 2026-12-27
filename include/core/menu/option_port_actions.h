#ifndef GT3_CORE_MENU_OPTION_PORT_ACTIONS_H
#define GT3_CORE_MENU_OPTION_PORT_ACTIONS_H

namespace gt2k_menu {

// The option page as its actions use it: the port to configure, the key config device type
// (Japan does not store one) and the page's copy of the game status.
struct PortSelection {
    unsigned char page[0xe50];
    int port;
    int deviceType;
    unsigned char statusCopy[0x888];
};

// The key config device types the option page can ask for.
enum { DeviceWheel = 2, DeviceJaguarWheel = 3 };

void commitOptions();
void retrieveOptions();
void setDefaultOptions(PortSelection *state);
void selectFirstPort(PortSelection *state);
void selectSecondPort(PortSelection *state);
void selectFirstPortJaguar(PortSelection *state);
void selectSecondPortJaguar(PortSelection *state);

} // namespace gt2k_menu

#endif
