#ifndef GT3_CORE_MENU_MENU_ENTRY_H
#define GT3_CORE_MENU_MENU_ENTRY_H

// Entries of the tables a page looks its items and handlers up in by name.

struct MenuEntry_8 {
    const char *name;
    void *f1;

    MenuEntry_8(const char *n, void *a1 = 0) : name(n), f1(a1) {}
};

struct MenuEntry_24 {
    const char *name;
    void *f1;
    int f2;
    int f3;
    int f4;
    int f5;

    MenuEntry_24(const char *n, void *a1 = 0, int a2 = 0, int a3 = 0, int a4 = 0, int a5 = 0)
        : name(n), f1(a1), f2(a2), f3(a3), f4(a4), f5(a5) {}
};

#endif
