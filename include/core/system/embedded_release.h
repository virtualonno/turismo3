#ifndef GT3_CORE_SYSTEM_EMBEDDED_RELEASE_H
#define GT3_CORE_SYSTEM_EMBEDDED_RELEASE_H

// GNU v2 layout for objects with five words before the dispatch pointer.
// A zero argument destroys the element without freeing its enclosing array.
struct EmbeddedRelease {
    unsigned int header[5];
    virtual void destroy(int flags);
};

#endif
