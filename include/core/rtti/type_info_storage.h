#ifndef CORE_RTTI_TYPE_INFO_STORAGE_H
#define CORE_RTTI_TYPE_INFO_STORAGE_H

/* The type information of a class whose generated name cannot be spelled. The compiler gives
   its own type information common storage; in source, a template's static member gets it too. */
template <class Described>
struct TypeInfoStorage {
    static int words[3];
};
template <class Described>
int TypeInfoStorage<Described>::words[3];

#endif /* CORE_RTTI_TYPE_INFO_STORAGE_H */
