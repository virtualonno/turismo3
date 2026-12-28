#ifndef GT3_CORE_MENU_BUTTON_DTOR_HOSTS_H
#define GT3_CORE_MENU_BUTTON_DTOR_HOSTS_H

// An owned child, destroyed through the table after its first 28 bytes.
struct VirtualDtorObj {
    unsigned char objectHeader[0x1c];
    virtual ~VirtualDtorObj();
};

#endif
