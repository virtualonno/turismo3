#include "core/graphics/model_resource.h"
#include "core/menu/free_agent.h"
#include "core/menu/image_gz.h"
#include "core/menu/item_def.h"
#include "core/system/heap_operations.h"
#include "loader/inflate.h"

extern void *currentMenuHeapAddress();

// The texels of an image as its page stores them: their unpacked size, then packed or ready data.
struct PackedImage {
    unsigned int size;
    unsigned char *data;
};

ImageGzBuffer::ImageGzBuffer(int layout, int texture) {
    const PackedImage *packed = reinterpret_cast<const PackedImage *>(texture);
    attached = false;
    if (reinterpret_cast<const gt2k_menu::ItemDef *>(layout)->flags & 0x40000) {
        data = pdistdAllocatorAllocate(currentMenuHeapAddress(), packed->size, 16);
        GZIP::InflateBase(static_cast<unsigned char *>(data), packed->data);
        relocateTexture(data);
        owned = 1;
    } else {
        data = packed->data;
        owned = 0;
    }
}

ImageGzBuffer::~ImageGzBuffer() {
}

void ImageGzObject::attach(gt2k_menu::Object *parent) {
    if (owned) {
        gt2k_menu::FreeAgent *agent = new gt2k_menu::FreeAgent(data);
        agent->attachTo(parent);
    }
    attached = true;
}
