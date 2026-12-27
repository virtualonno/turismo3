#ifndef CORE_RACE_PLAYER_EQUIPMENT_VIEW_H
#define CORE_RACE_PLAYER_EQUIPMENT_VIEW_H

extern "C" void destroyCarEquipments(void *, int);

struct CarEquipmentState {
    unsigned long data[61];
    CarEquipmentState(const CarEquipmentState &);
    ~CarEquipmentState() { destroyCarEquipments(this, 2); }
};

extern CarEquipmentState *copyEquipment(CarEquipmentState *, const CarEquipmentState *);

struct EquipmentSlot {
    unsigned char data[480];
    int enabled;
    int reserved;
    int id;
};

struct PlayerInfoView {
    char data[112];
    CarEquipmentState car;
    void setSinglePlayerEquipment(CarEquipmentState equipment);
    void setSolitaireEquipment(CarEquipmentState equipment);
};

#endif
