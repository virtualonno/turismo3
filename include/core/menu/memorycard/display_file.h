#ifndef GT3_CORE_MENU_MEMORYCARD_DISPLAY_FILE_H
#define GT3_CORE_MENU_MEMORYCARD_DISPLAY_FILE_H

#ifdef __GNUG__
#pragma interface
#endif

// A memory card file as the title writers reach it: only its title slots are used.
struct DisplayFileBase {
    void *links[2];
    virtual void reserved1();
    virtual void reserved2();
    virtual void reserved3();
    virtual void reserved4();
    virtual void reserved5();
    virtual void reserved6();
    virtual void reserved7();
    virtual char *title();
    virtual int titleSize();
};

struct DisplayFile : DisplayFileBase {
    unsigned char fileHeader[110 - 12];
    short titleLineBreak;
};

#endif
