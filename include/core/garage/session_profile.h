#ifndef CORE_GARAGE_SESSION_PROFILE_H
#define CORE_GARAGE_SESSION_PROFILE_H

/* The menu page to reopen, by name, and the entry selected on it. */
struct SessionProfile {
    char name[64];
    int index;

    void set(const char *text, int slot);
    SessionProfile *getName(char *out);
};

#endif
