#ifndef CORE_GARAGE_GARAGE_ENTRIES_H
#define CORE_GARAGE_GARAGE_ENTRIES_H

namespace gt2k_menu {
class pCell;
class pList;
}

/* The cars and wheels a player owns lie in fixed pools. The entries in use hang on a list by the
   links and the dispatch table that every list cell starts with. */
struct CarEntryState {
    int present;
    int index;                          // counts the cars in the order they were added
};

struct GarageCarInfo;

struct GarageCarEntry {
    GarageCarEntry *next, *previous;
    void *dispatch;
    int reserved;
    unsigned char info[536];
    CarEntryState state;

    GarageCarInfo *car() { return reinterpret_cast<GarageCarInfo *>(info); }
    const GarageCarInfo *car() const { return reinterpret_cast<const GarageCarInfo *>(info); }
    int inUse() const { return state.present; }
};

void populateCarEntry(GarageCarEntry *entry, const char *name);
GarageCarEntry *copyCarEntry(GarageCarEntry *dest, const GarageCarEntry *src);

struct WheelSaveData {
    int present;
    char name[64];
};

struct WheelEntry {
    WheelEntry *next, *previous;
    void *dispatch;
    WheelSaveData data;

    int inUse() const { return data.present; }
};

/* A gt2k_menu::pList whose cells are known to be cars or wheels. */
template <class T> struct InventoryList {
    T *head, *tail;
    void *dispatch;

    gt2k_menu::pList *cells() { return reinterpret_cast<gt2k_menu::pList *>(this); }
};

// Steps past each entry before returning it.
template <class T> struct InventoryCursor {
    T *current;
    InventoryList<T> *owner;

    InventoryCursor(InventoryList<T> *list) : current(list->head), owner(list) {}
    void advance() { current = current ? current->next : 0; }
    T *next() {
        T *entry = current;
        advance();
        return entry;
    }
};

#endif
