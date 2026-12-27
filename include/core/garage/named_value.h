#ifndef CORE_GARAGE_NAMED_VALUE_H
#define CORE_GARAGE_NAMED_VALUE_H

struct NamedValue {
    char name[64];
    int value;

    NamedValue();
    void set(const char *, int);
};

#endif
