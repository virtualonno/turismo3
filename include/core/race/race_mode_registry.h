#ifndef CORE_RACE_RACE_MODE_REGISTRY_H
#define CORE_RACE_RACE_MODE_REGISTRY_H

struct RaceModeDescriptor {
    const char *name;
    unsigned int size;
    void *(*create)();
    void *(*construct)(void *memory, unsigned int capacity);
};

struct RaceModeRegistration {
    RaceModeRegistration *next;
    const RaceModeDescriptor *mode;

    static RaceModeRegistration *head;
    static unsigned int maximumSize;

    RaceModeRegistration *link(const RaceModeDescriptor *descriptor);
};

// Each race mode has one static registration, which links itself into the list at startup.
struct RaceModeStartup : RaceModeRegistration {
    explicit RaceModeStartup(const RaceModeDescriptor *descriptor) { link(descriptor); }
};

// The registry passes capacity in a1; the placement factories use only a0.
#define REGISTER_RACE_MODE(Mode) \
    RaceModeDescriptor Mode##Descriptor = { \
        #Mode, sizeof(Mode), reinterpret_cast<void *(*)()>(&Mode::create), \
        reinterpret_cast<void *(*)(void *, unsigned int)>(&Mode::construct) \
    }; \
    RaceModeStartup Mode##Registration(&Mode##Descriptor);

#endif
