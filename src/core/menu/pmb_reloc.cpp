#include "gt3/compiler.h"
#include "core/graphics/model_resource.h"

struct PmbRelocEntry {
    unsigned int offset;
};

unsigned int relocatePmbImage(unsigned int param_0, unsigned int param_1) {
    struct PmbRelocEntry *val_1;
    int val_2;

    val_1 = (struct PmbRelocEntry *)param_1;
    val_2 = val_1->offset;
    val_1->offset = param_0 + val_2;
    return (ee_u64)val_2;
}

struct PmbSub8 {
    unsigned char pad00[0x08];
    void *a;
    void *b;
};

void relocatePmbSub8(char *base, PmbSub8 *sub) {
    unsigned long offA = reinterpret_cast<unsigned long>(sub->a);
    sub->a = base + offA;
    unsigned long offB = reinterpret_cast<unsigned long>(sub->b);
    sub->b = base + offB;
}

struct PmbItem {
    char name[64];
    unsigned int flags;
    float x, y, order, width, height;
    void *image;
    PmbItem *child;
    void *uv;
    void *colors;
    PmbSub8 *text;
};

struct PmbGroup {
    char name[64];
    int itemCount;
    PmbItem **items;
    int hiddenCount;
    PmbItem **hidden;
};

struct PmbPage {
    char name[64];
    int itemCount;
    PmbItem **items;
    int groupCount;
    PmbGroup **groups;
};

struct PmbTexture {
    int size;
    unsigned char *data;
};

struct PmbRoot {
    int pageCount;
    PmbPage **pages;
    int textureCount;
    PmbTexture *textures;
};

void relocatePmbItem(char *base, PmbItem *item) {
    unsigned long offset;
    if ((item->flags & 0x30000) == 0x10000) {
        offset = reinterpret_cast<unsigned long>(item->image);
        item->image = reinterpret_cast<void *>(base + offset);
        relocatePmbImage(reinterpret_cast<unsigned int>(base), reinterpret_cast<unsigned int>(item->image));
    }
    if (item->flags & 8) {
        offset = reinterpret_cast<unsigned long>(item->child);
        item->child = reinterpret_cast<PmbItem *>(base + offset);
        relocatePmbItem(base, item->child);
    }
    if (item->flags & 1) {
        offset = reinterpret_cast<unsigned long>(item->uv);
        item->uv = reinterpret_cast<void *>(base + offset);
    }
    if (item->flags & 2) {
        offset = reinterpret_cast<unsigned long>(item->colors);
        item->colors = reinterpret_cast<void *>(base + offset);
    }
    if (item->flags & 4) {
        offset = reinterpret_cast<unsigned long>(item->text);
        item->text = reinterpret_cast<PmbSub8 *>(base + offset);
        relocatePmbSub8(base, item->text);
    }
}

void relocatePmbGroup(char *base, PmbGroup *group) {
    unsigned long offset;
    offset = reinterpret_cast<unsigned long>(group->items);
    group->items = reinterpret_cast<PmbItem **>(base + offset);
    for (int i = 0; i < group->itemCount; ++i) {
        offset = reinterpret_cast<unsigned long>(group->items[i]);
        group->items[i] = reinterpret_cast<PmbItem *>(base + offset);
        relocatePmbItem(base, group->items[i]);
    }
    offset = reinterpret_cast<unsigned long>(group->hidden);
    group->hidden = reinterpret_cast<PmbItem **>(base + offset);
    for (int j = 0; j < group->hiddenCount; ++j) {
        offset = reinterpret_cast<unsigned long>(group->hidden[j]);
        group->hidden[j] = reinterpret_cast<PmbItem *>(base + offset);
        relocatePmbItem(base, group->hidden[j]);
    }
}

void relocatePmbPage(char *base, PmbPage *page) {
    unsigned long offset;
    offset = reinterpret_cast<unsigned long>(page->items);
    page->items = reinterpret_cast<PmbItem **>(base + offset);
    for (int i = 0; i < page->itemCount; ++i) {
        offset = reinterpret_cast<unsigned long>(page->items[i]);
        page->items[i] = reinterpret_cast<PmbItem *>(base + offset);
        relocatePmbItem(base, page->items[i]);
    }
    offset = reinterpret_cast<unsigned long>(page->groups);
    page->groups = reinterpret_cast<PmbGroup **>(base + offset);
    for (int j = 0; j < page->groupCount; ++j) {
        offset = reinterpret_cast<unsigned long>(page->groups[j]);
        page->groups[j] = reinterpret_cast<PmbGroup *>(base + offset);
        relocatePmbGroup(base, page->groups[j]);
    }
}

void relocatePmbRoot(char *base, PmbRoot *root) {
    unsigned long offset;
    offset = reinterpret_cast<unsigned long>(root->pages);
    root->pages = reinterpret_cast<PmbPage **>(base + offset);
    for (int i = 0; i < root->pageCount; ++i) {
        offset = reinterpret_cast<unsigned long>(root->pages[i]);
        root->pages[i] = reinterpret_cast<PmbPage *>(base + offset);
        relocatePmbPage(base, root->pages[i]);
    }
    offset = reinterpret_cast<unsigned long>(root->textures);
    root->textures = reinterpret_cast<PmbTexture *>(base + offset);
    for (int j = 0; j < root->textureCount; ++j) {
        offset = reinterpret_cast<unsigned long>(root->textures[j].data);
        root->textures[j].data = reinterpret_cast<unsigned char *>(base + offset);
        unsigned char *data = root->textures[j].data;
        unsigned int magic = data[0] | (data[1] << 8) | (data[2] << 16) | (data[3] << 24);
        if (magic == 0x31786554)
            relocateTexture(data);
    }
}
