#ifndef GT3_CORE_GARAGE_CAR_INFORMATION_H
#define GT3_CORE_GARAGE_CAR_INFORMATION_H

#include "core/race/engine_condition.h"

#ifdef __GNUG__
#pragma interface
#endif

// The parts fitted to one car, as a save holds them.
class CarSaveEquipments {
    unsigned long m_equipment[58];
};

// The parameter database that describes them; see parameter_database.h.
class CarDataBase {
    unsigned m_database[3];

public:
    virtual ~CarDataBase();
};

class CarEquipments : public CarSaveEquipments, public CarDataBase {
    unsigned long m_state;

public:
    virtual ~CarEquipments();
};

// What else a save holds of a car: a bit for each part that it owns, by part type, and the
// state of its engine.
struct CarSaveInformation {
    unsigned char parts[12];
    EngineCondition engine;
};

class CarInformation : public CarEquipments, public CarSaveInformation {
public:
    virtual ~CarInformation();
};

#endif
