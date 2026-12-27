#ifndef CORE_SYSTEM_STEERING_PORT_H
#define CORE_SYSTEM_STEERING_PORT_H

#ifdef __GNUG__
#pragma interface
#endif
#include "core/system/control_ports.h"

inline SteeringPSPort::SteeringPSPort() : pad(0), wheel(0) {}
inline void SteeringPSPort::initialize(PSPort *p, USBSteeringPort *w) { pad = p; wheel = w; }
inline void SteeringPSPort::update() {} // Both inputs have already been updated by the registry.

#endif
