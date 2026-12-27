#ifndef CORE_RACE_REPLAY_HEADER_H
#define CORE_RACE_REPLAY_HEADER_H

// "GT2K", little endian.
const int REPLAY_MAGIC = 0x4b325447;
const int REPLAY_VERSION = 0x30000;
const int REPLAY_HEADER_SIZE = 6428;
const int REPLAY_MAX_CARS = 8;
// The header and the recorded input behind it.
const int REPLAY_DATA_SIZE = 0x41940;

struct RecordedRaceSettings {
    int words[6];
};

struct ReplayGridSettings {
    unsigned int words[8];
};

// The driver options in the order a replay stores them.
enum ReplayDriverOption {
    REPLAY_DRIVER_AUTOMATIC,
    REPLAY_DRIVER_ASSISTED,
    REPLAY_DRIVER_TIRE_GRADE,
    REPLAY_DRIVER_GHOST,
    REPLAY_DRIVER_HUMAN,
    REPLAY_DRIVER_OPTIONS
};

// copyEquipment also writes 24 bytes of runtime state after the saved
// equipment; the grid settings are stored over them.
struct ReplayCar {
    unsigned char equipment[464];
    ReplayGridSettings gridSettings;
    int driverMode;
    int gridPosition;
    signed char driverOptions[REPLAY_DRIVER_OPTIONS];
    unsigned char reserved[640 - 509];
};

struct ReplayHeader {
    int size;
    int magic;
    int version;
    char className[64];
    RecordedRaceSettings settings;
    unsigned long eventId;
    unsigned long courseId;
    unsigned int totalTime;
    unsigned int bestTime;
    unsigned char cleared[128];
    unsigned char reserved[1296 - 256];
    // The count has a whole doubleword to itself in the file.
    union {
        int carCount;
        unsigned long carCountSlot;
    };
    ReplayCar cars[REPLAY_MAX_CARS];
    int extraSize;
};

#endif
