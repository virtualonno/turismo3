#ifndef GT3_CORE_GARAGE_GARAGE_CAR_BASE_INFO_H
#define GT3_CORE_GARAGE_GARAGE_CAR_BASE_INFO_H

// One base class of a garage car, as the run-time type record lists it: the base's type,
// then its offset in the object with the access bits above.
struct GarageCarBaseInfo {
    void *type;
    unsigned offsetAndAccess;
};

#endif
