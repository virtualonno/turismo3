#ifndef CORE_RACE_MACHINE_TEST_INFORMATION_H
#define CORE_RACE_MACHINE_TEST_INFORMATION_H

#include "core/race/race_entry.h"
#include "game/RaceInformation.h"

class RaceOrganization;
struct CarEquipmentState;

// The single car and two options of a machine test.
class RaceMachineTestInformation : public RaceInformation {
    int options[2];
    EntryCarSpec car;

public:
    virtual ~RaceMachineTestInformation();
    void selectCar(unsigned long id);
    void setCar(const CarEquipmentState *equipment);
    int firstOption() const;
    void setFirstOption(int value);
    int secondOption() const;
    void setSecondOption(int value);
    virtual void initializeGrid(RaceOrganization *organization) const;
};

#endif
