#ifndef GT3_CORE_RACE_STATE_FIELDS_H
#define GT3_CORE_RACE_STATE_FIELDS_H

struct SlotFlags { unsigned char prefix[0xb0]; unsigned mask; unsigned char flags[8];
};

#endif
