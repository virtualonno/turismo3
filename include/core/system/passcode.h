#ifndef CORE_SYSTEM_PASSCODE_H
#define CORE_SYSTEM_PASSCODE_H

#include "gt3/edition_manifest.h"

// The passcode packs the ten fields; the name travels with them unpacked.
struct PasscodeRecord {
    int fields[10];
    const char *name;

    int operator==(const PasscodeRecord &other) const;
};

// The leading passcode field sets the European release apart.
const int PASSCODE_REGION = GT3_PASSCODE_REGION;

// Prints a record as a decimal passcode of the given width.
void formatPasscode(const PasscodeRecord &record, char *text, unsigned width);

#endif
