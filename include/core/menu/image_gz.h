#ifndef GT3_CORE_MENU_IMAGE_GZ_H
#define GT3_CORE_MENU_IMAGE_GZ_H

namespace gt2k_menu {
class Object;
}

// A menu image in memory. Packed texels are unpacked onto the menu heap, ready ones are used in place.
struct ImageGzObject {
    void *data;
    int owned;
    bool attached;

    // Hands unpacked texels to an object that frees them along with the parent.
    void attach(gt2k_menu::Object *parent);
};

struct ImageGzBuffer : ImageGzObject {
    ImageGzBuffer(int layout, int texture);
    ~ImageGzBuffer();
};

#endif
