#ifndef GT3_CORE_GARAGE_EQUIPMENT_STRING_TABLES_H
#define GT3_CORE_GARAGE_EQUIPMENT_STRING_TABLES_H

struct EquipmentStringTables {
    unsigned char equipment[468];
    const char *names;
    const char *descriptions;
};

// A garage car: its list links, then the equipment it carries.
struct GarageCarParts {
    unsigned char link[16];
    EquipmentStringTables parts;
};

#endif
