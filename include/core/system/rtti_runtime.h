#ifndef CORE_SYSTEM_RTTI_RUNTIME_H
#define CORE_SYSTEM_RTTI_RUNTIME_H

extern "C" {
void __rtti_user(void *type, const char *name);
void __rtti_si(void *type, const char *name, void *base);
void __rtti_class(void *type, const char *name, const void *bases, int count);
void __builtin_delete(void *ptr);
}

#endif
