#ifndef GT3_CORE_GARAGE_RACE_MODE_DATABASE_DEFERRED_H
#define GT3_CORE_GARAGE_RACE_MODE_DATABASE_DEFERRED_H

#ifdef __GNUG__
#pragma interface
#endif

#include "gt3/compiler.h"

inline ee_u64 raceModeHeaderCount(unsigned int param_0) {
    return *(unsigned short *)(*(unsigned char * *)(unsigned char *)(unsigned int)param_0 + 8);
}

inline ee_u64 raceModeHeaderVersion(unsigned int param_0) {
    return *(unsigned short *)(*(unsigned char * *)(unsigned char *)(unsigned int)param_0 + 4);
}

inline ee_u64 raceModeEntryByte9(unsigned int param_0) {
    return *(unsigned char *)(*(unsigned char * *)(unsigned char *)(param_0 + 8) + 9);
}

inline ee_u64 raceModeEntryByte10(unsigned int param_0) {
    return *(unsigned char *)(*(unsigned char * *)(unsigned char *)(param_0 + 8) + 10);
}

inline ee_u64 raceModeEntryByte11(unsigned int param_0) {
    return *(unsigned char *)(*(unsigned char * *)(unsigned char *)(param_0 + 8) + 11);
}

inline ee_u64 raceModeEntryByte12(unsigned int param_0) {
    return *(unsigned char *)(*(unsigned char * *)(unsigned char *)(param_0 + 8) + 12);
}

inline ee_u64 raceModeEntryByte13(unsigned int param_0) {
    return *(unsigned char *)(*(unsigned char * *)(unsigned char *)(param_0 + 8) + 13);
}

inline ee_u64 raceModeEntryByte14(unsigned int param_0) {
    return *(unsigned char *)(*(unsigned char * *)(unsigned char *)(param_0 + 8) + 14);
}

inline ee_u64 raceModeRuleShort8(unsigned int param_0) {
    return *(unsigned short *)(*(unsigned char * *)(unsigned char *)(param_0 + 12) + 8);
}

inline ee_u64 raceModeRuleShort10(unsigned int param_0) {
    return *(unsigned short *)(*(unsigned char * *)(unsigned char *)(param_0 + 12) + 10);
}

inline ee_u64 raceModeRuleSigned24(unsigned int param_0) {
    return (short)*(unsigned short *)(*(unsigned char * *)(unsigned char *)(param_0 + 12) + 24);
}

inline ee_u64 raceModeRuleSigned30(unsigned int param_0) {
    return (short)*(unsigned short *)(*(unsigned char * *)(unsigned char *)(param_0 + 12) + 30);
}

inline ee_u64 raceModeRuleSigned32(unsigned int param_0) {
    return (short)*(unsigned short *)(*(unsigned char * *)(unsigned char *)(param_0 + 12) + 32);
}

inline ee_u64 raceModeRuleSigned26(unsigned int param_0) {
    return (short)*(unsigned short *)(*(unsigned char * *)(unsigned char *)(param_0 + 12) + 26);
}

inline ee_u64 raceModeRuleSigned28(unsigned int param_0) {
    return (short)*(unsigned short *)(*(unsigned char * *)(unsigned char *)(param_0 + 12) + 28);
}

inline ee_u64 raceModeRuleShort18(unsigned int param_0) {
    return *(unsigned short *)(*(unsigned char * *)(unsigned char *)(param_0 + 12) + 18);
}

inline ee_u64 raceModeRuleShort12(unsigned int param_0) {
    return *(unsigned short *)(*(unsigned char * *)(unsigned char *)(param_0 + 12) + 12);
}

#endif
