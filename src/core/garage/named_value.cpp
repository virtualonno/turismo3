#include "core/garage/named_value.h"
#include <string.h>

int garageNamesMatch(const char *a, const char *b);

NamedValue::NamedValue() : value(0) {
    name[0] = 0;
}

void NamedValue::set(const char *key, int data) {
    strcpy(name, key);
    value = data;
}

int lookupNamedValue(NamedValue *entry, const char *key) {
    if (garageNamesMatch(entry->name, key))
        return entry->value;
    return 0;
}
