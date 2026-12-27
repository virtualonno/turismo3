#ifndef CORE_GARAGE_GARAGE_CAR_INFO_H
#define CORE_GARAGE_GARAGE_CAR_INFO_H

#include "core/garage/car_information.h"
#include "core/race/race_entry.h"

/* A car of the garage: the data of the retail class CarInformation. */
struct GarageCarInfo : EntryCarSpec {
    CarSaveInformation service;
};

#endif
