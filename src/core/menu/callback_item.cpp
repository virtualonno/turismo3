#include "core/menu/operator_base.h"
#include "core/menu/operator_list.h"
#include "core/menu/callback_item.h"
#include "core/system/heap_operations.h"

extern void *currentMenuHeapAddress();
extern "C" {
void startTransitiveScript(void *self, const void *cmd);
const void *findPageItemResourceTexture__FUiUi(const void *res, const void *def);
}

namespace gt2k_menu {

CallbackItem::CallbackItem(int n, int (*fn)(void *), void *ctx)
    : count(n), select(fn), context(ctx), current(-1) {
    items = static_cast<Item **>(pdistdAllocatorAllocate(currentMenuHeapAddress(), count * sizeof(Item *), 16));
    for (int i = 0; i < count; ++i) {
        items[i] = 0;
    }
}

CallbackItem::~CallbackItem() {
    for (int i = 0; i < count; ++i) {
        if (items[i]) {
            delete items[i];
            items[i] = 0;
        }
    }
    pdistdAllocatorFree(currentMenuHeapAddress(), items);
    items = 0;
}

void CallbackItem::setItem(ResourceChild *entry, PageResources *resources, int index) {
    if (entry) {
        int tex = reinterpret_cast<int>(findPageItemResourceTexture__FUiUi(resources, entry));
        items[index] = new Item(reinterpret_cast<int>(entry), tex);
    }
}

void CallbackItem::setItem(const char *name, PageResources *resources, int index) {
    setItem(resources->hiddenChild(name), resources, index);
}

void CallbackItem::addCommand(const void *cmd) {
    for (int i = 0; i < count; ++i) {
        if (items[i]) {
            startTransitiveScript(items[i], cmd);
        }
    }
}

void CallbackItem::onUpdate() {
    for (int i = 0; i < count; ++i) {
        if (items[i])
            items[i]->onUpdate();
    }
    int idx = select(context);
    current = idx;
    if (idx >= 0 && idx < count && items[idx]) {
        reinterpret_cast<float *>(this)[6] = reinterpret_cast<float *>(items[idx])[6];
    }
}

void CallbackItem::onDraw() {
    if (current >= 0 && current < count && items[current])
        items[current]->onDraw();
}

} // namespace gt2k_menu
