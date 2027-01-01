#ifndef GT3_CORE_GARAGE_RACE_MODE_DATABASE_DEFERRED_H
#define GT3_CORE_GARAGE_RACE_MODE_DATABASE_DEFERRED_H

#ifdef __GNUG__
#pragma interface
#endif

#include "core/garage/race_mode_database.h"

struct RaceModeTableHeader {
    unsigned int magic;
    unsigned short version;
    unsigned short flags;
    unsigned short count;
    unsigned short stride;
};

struct RaceModeRuleRecord {
    unsigned long key;
    unsigned short unsignedRules[8];
    short signedRules[5];
};

inline unsigned long raceModeHeaderCount(unsigned int database) {
    const RaceModeDatabase *db = reinterpret_cast<const RaceModeDatabase *>(database);
    return db->modes->count;
}

inline unsigned long raceModeHeaderVersion(unsigned int database) {
    const RaceModeDatabase *db = reinterpret_cast<const RaceModeDatabase *>(database);
    return reinterpret_cast<const RaceModeTableHeader *>(db->modes)->version;
}

inline unsigned long raceModeEntryByte9(unsigned int database) {
    const RaceModeDatabase *db = reinterpret_cast<const RaceModeDatabase *>(database);
    return db->mode->reserved[0];
}

inline unsigned long raceModeEntryByte10(unsigned int database) {
    const RaceModeDatabase *db = reinterpret_cast<const RaceModeDatabase *>(database);
    return db->mode->reserved[1];
}

inline unsigned long raceModeEntryByte11(unsigned int database) {
    const RaceModeDatabase *db = reinterpret_cast<const RaceModeDatabase *>(database);
    return db->mode->reserved[2];
}

inline unsigned long raceModeEntryByte12(unsigned int database) {
    const RaceModeDatabase *db = reinterpret_cast<const RaceModeDatabase *>(database);
    return db->mode->reserved[3];
}

inline unsigned long raceModeEntryByte13(unsigned int database) {
    const RaceModeDatabase *db = reinterpret_cast<const RaceModeDatabase *>(database);
    return db->mode->reserved[4];
}

inline unsigned long raceModeEntryByte14(unsigned int database) {
    const RaceModeDatabase *db = reinterpret_cast<const RaceModeDatabase *>(database);
    return db->mode->reserved[5];
}

inline unsigned long raceModeRuleShort8(unsigned int database) {
    const RaceModeDatabase *db = reinterpret_cast<const RaceModeDatabase *>(database);
    return reinterpret_cast<const RaceModeRuleRecord *>(db->detail)->unsignedRules[0];
}

inline unsigned long raceModeRuleShort10(unsigned int database) {
    const RaceModeDatabase *db = reinterpret_cast<const RaceModeDatabase *>(database);
    return reinterpret_cast<const RaceModeRuleRecord *>(db->detail)->unsignedRules[1];
}

inline unsigned long raceModeRuleSigned24(unsigned int database) {
    const RaceModeDatabase *db = reinterpret_cast<const RaceModeDatabase *>(database);
    return reinterpret_cast<const RaceModeRuleRecord *>(db->detail)->signedRules[0];
}

inline unsigned long raceModeRuleSigned30(unsigned int database) {
    const RaceModeDatabase *db = reinterpret_cast<const RaceModeDatabase *>(database);
    return reinterpret_cast<const RaceModeRuleRecord *>(db->detail)->signedRules[3];
}

inline unsigned long raceModeRuleSigned32(unsigned int database) {
    const RaceModeDatabase *db = reinterpret_cast<const RaceModeDatabase *>(database);
    return reinterpret_cast<const RaceModeRuleRecord *>(db->detail)->signedRules[4];
}

inline unsigned long raceModeRuleSigned26(unsigned int database) {
    const RaceModeDatabase *db = reinterpret_cast<const RaceModeDatabase *>(database);
    return reinterpret_cast<const RaceModeRuleRecord *>(db->detail)->signedRules[1];
}

inline unsigned long raceModeRuleSigned28(unsigned int database) {
    const RaceModeDatabase *db = reinterpret_cast<const RaceModeDatabase *>(database);
    return reinterpret_cast<const RaceModeRuleRecord *>(db->detail)->signedRules[2];
}

inline unsigned long raceModeRuleShort18(unsigned int database) {
    const RaceModeDatabase *db = reinterpret_cast<const RaceModeDatabase *>(database);
    return reinterpret_cast<const RaceModeRuleRecord *>(db->detail)->unsignedRules[5];
}

inline unsigned long raceModeRuleShort12(unsigned int database) {
    const RaceModeDatabase *db = reinterpret_cast<const RaceModeDatabase *>(database);
    return reinterpret_cast<const RaceModeRuleRecord *>(db->detail)->unsignedRules[2];
}

#endif
