#include "core/system/heap_operations.h"
#include "core/menu/interrupt_lock.h"
#include "core/menu/menu_vtable_slots.h"

extern "C" void pdistdYieldThread(void);
extern "C" void qsort(void *base, unsigned int nmemb, unsigned int size,
                      int (*compar)(const void *, const void *));

struct MenuObjectSlot {
    short adjust, index;
    void (*function)();
};

struct MenuObject {
    MenuObject *prev;
    MenuObject *next;
    MenuObject *first;
    MenuObject *last;
    MenuObject *parent;
    int state;
    float priority;
    virtual void destroy(int flags);
    virtual void update();
    virtual void draw();
    virtual int isVisible();
    virtual void onEvent(void *);
};

struct MenuObjectRaw {
    MenuObject *prev;
    MenuObject *next;
    MenuObject *first;
    MenuObject *last;
    MenuObject *parent;
    int state;
    float priority;
    const void *vtable;
    int paused;
};

void *currentMenuHeapAddress();
extern "C" void *__nw__Q29gt2k_menu6ObjectUi(unsigned int size);
extern "C" int countAlive__Q29gt2k_menu10RootObject(MenuObject *root);

__asm__(".comm menuRootTypeInfo,16,16\n"
        ".comm __tiQ29gt2k_menu6Object,8,8");

extern "C" {
extern int menuObjectTypeInfo[2] __asm__("__tiQ29gt2k_menu6Object");
extern int menuRootTypeInfo[4];
}

extern "C" {
extern const char menuRootTypeName[];
extern const char menuObjectTypeName[];
int countAliveFrom__Q29gt2k_menu10RootObjectPQ29gt2k_menu6Object(MenuObject *root, MenuObject *node);
int countAllFrom__Q29gt2k_menu10RootObjectPQ29gt2k_menu6Object(MenuObject *root, MenuObject *node);
void *__tfQ29gt2k_menu6Object(void);

void slot___tfQ29gt2k_menu10RootObject() __asm__("__tfQ29gt2k_menu10RootObject");
void slot__$_Q29gt2k_menu10RootObject() __asm__("_$_Q29gt2k_menu10RootObject");
void slot_onUpdate__Q29gt2k_menu10RootObject() __asm__("onUpdate__Q29gt2k_menu10RootObject");
void slot_drawTree__Q29gt2k_menu10RootObject() __asm__("drawTree__Q29gt2k_menu10RootObject");
void slot___tfQ29gt2k_menu6Object() __asm__("__tfQ29gt2k_menu6Object");
void slot__$_Q29gt2k_menu6Object() __asm__("_$_Q29gt2k_menu6Object");
}

// RootObject updates its whole tree and draws it in order of priority.
extern const MenuObjectSlot menuRootDispatch[] __asm__("_vt$Q29gt2k_menu10RootObject");
extern const MenuObjectSlot menuRootDispatch[] = {
    { 0, 0, slot___tfQ29gt2k_menu10RootObject },
    { 0, 0, slot__$_Q29gt2k_menu10RootObject },
    { 0, 0, slot_onUpdate__Q29gt2k_menu10RootObject },
    { 0, 0, slot_drawTree__Q29gt2k_menu10RootObject },
    { 0, 0, slot_onEvent__Q29gt2k_menu6Object },
    { 0, 0, slot_onReserved__Q29gt2k_menu6Objecti },
};

extern const MenuObjectSlot menuObjectDispatch[] __asm__("_vt$Q29gt2k_menu6Object");
extern const MenuObjectSlot menuObjectDispatch[] = {
    { 0, 0, slot___tfQ29gt2k_menu6Object },
    { 0, 0, slot__$_Q29gt2k_menu6Object },
    { 0, 0, slot_menuObjectOnUpdate },
    { 0, 0, slot_menuObjectOnDraw },
    { 0, 0, slot_onEvent__Q29gt2k_menu6Object },
    { 0, 0, slot_onReserved__Q29gt2k_menu6Objecti },
};

extern "C" {
extern const char menuRootTypeName[] = "Q29gt2k_menu10RootObject";
extern const char menuObjectTypeName[] = "Q29gt2k_menu6Object";
}

extern "C" void *__Q29gt2k_menu6Object(MenuObjectRaw *object);
extern "C" void *allocMenuObjectArray(unsigned int size);
extern "C" void freeMenuObjectArray(void *ptr);
extern "C" void insertMenuObjectAfter(MenuObject *node, MenuObject *after);
extern "C" void attachTo__Q29gt2k_menu6ObjectPQ29gt2k_menu6Object(MenuObject *node, MenuObject *parent);
extern "C" void attachMenuObjectByPriority(MenuObject *node, MenuObject *parent);
extern "C" void detachMenuObject(MenuObject *node);
extern "C" void broadcastEvent__Q29gt2k_menu6ObjectPv(MenuObject *node, void *msg);
extern "C" void broadcastMenuEventRecursive(MenuObject *node, void *msg);
extern "C" void visit__Q29gt2k_menu6ObjectPFvPQ29gt2k_menu6ObjectPvT2T2_vPvT2T2(MenuObject *node, void (*fn)(MenuObject *, void *, void *, void *), void *userData0, void *userData1, void *userData2);
extern "C" void visitMenuObjectsRecursive(MenuObject *node, void (*fn)(MenuObject *, void *, void *, void *), void *userData0, void *userData1, void *userData2);
extern "C" void markDead__Q29gt2k_menu6Object(MenuObject *node);
extern "C" void *__Q29gt2k_menu10RootObject(MenuObjectRaw *root);
extern "C" void _$_Q29gt2k_menu10RootObject(MenuObjectRaw *root, int flags);
extern "C" void deleteMenuObjectTree(MenuObject *node);
extern "C" void clear__Q29gt2k_menu10RootObject(MenuObject *root);
extern "C" void onUpdate__Q29gt2k_menu10RootObject(MenuObjectRaw *root);
extern "C" void updateMenuObjectTree(MenuObjectRaw *root, MenuObject *parent, MenuObject *node);
extern "C" void drawTree__Q29gt2k_menu10RootObject(MenuObject *root);
extern "C" void drawMenuObjectTree(MenuObject *root, MenuObject *node);
extern "C" MenuObject **collectVisibleMenuObjects(MenuObject *root, MenuObject **out, MenuObject *node);
extern "C" int compareMenuObjectPriority(const void *lhs, const void *rhs);
extern "C" void onDraw__Q29gt2k_menu10RootObject(MenuObject *root);
extern "C" void unlinkAndDeleteMenuObject(MenuObject *node);
extern "C" void deleteMenuObjectSubtree(MenuObject *node);
extern "C" void clearMenuRootTree(MenuObject *root);
extern "C" void _$_Q29gt2k_menu6Object(MenuObjectRaw *object, int flags);

extern "C" void *__Q29gt2k_menu6Object(MenuObjectRaw *object)
{
    object->prev = 0;
    object->vtable = menuObjectDispatch;
    object->next = 0;
    object->first = 0;
    object->last = 0;
    object->parent = 0;
    object->state = 0;
    object->priority = 0.0f;
    return object;
}

extern "C" void *__nw__Q29gt2k_menu6ObjectUi(unsigned int size)
{
    struct { unsigned int retry : 1; } policy;
    void *memory = 0;
    policy.retry = 1;
    while (policy.retry && !(memory = pdistdAllocatorAllocate(currentMenuHeapAddress(), size, 16)))
        pdistdYieldThread();
    return memory;
}

extern "C" void *allocMenuObjectArray(unsigned int size)
{
    return __nw__Q29gt2k_menu6ObjectUi(size);
}

extern "C" void __dl__Q29gt2k_menu6ObjectPv(void *ptr)
{
    pdistdAllocatorFree(currentMenuHeapAddress(), ptr);
}

extern "C" void freeMenuObjectArray(void *ptr)
{
    __dl__Q29gt2k_menu6ObjectPv(ptr);
}

extern "C" void insertMenuObjectAfter(MenuObject *node, MenuObject *after)
{
    int ie = disableInterrupts();
    node->prev = after;
    node->next = after->next;
    if (after->next)
        after->next->prev = node;
    after->next = node;
    node->parent = after->parent;
    if (node->parent->last == node->prev)
        node->parent->last = node;
    if (ie)
        EI();
}

extern "C" void attachTo__Q29gt2k_menu6ObjectPQ29gt2k_menu6Object(MenuObject *node, MenuObject *parent)
{
    int ie = disableInterrupts();
    MenuObject *last = parent->last;
    if (last) {
        node->prev = last;
        node->next = 0;
        last->next = node;
    } else {
        parent->first = node;
    }
    parent->last = node;
    node->parent = parent;
    if (ie)
        EI();
}

extern "C" void attachMenuObjectByPriority(MenuObject *node, MenuObject *parent)
{
    int ie = disableInterrupts();
    MenuObject *it = parent->first;
    if (it) {
        while (it && it->priority <= node->priority)
            it = it->next;
        if (!it) {
            it = parent->last;
            node->next = 0;
            node->prev = it;
            it->next = node;
            parent->last = node;
        } else {
            node->prev = it->prev;
            node->next = it;
            it->prev = node;
            if (node->prev)
                node->prev->next = node;
            else
                parent->first = node;
        }
    } else {
        parent->first = node;
        parent->last = node;
    }
    node->parent = parent;
    if (ie)
        EI();
}

extern "C" void detachMenuObject(MenuObject *node)
{
    int ie = disableInterrupts();
    if (node->parent) {
        if (node->parent->first == node)
            node->parent->first = node->next;
        if (node->parent->last == node)
            node->parent->last = node->prev;
        node->parent = 0;
    }
    if (node->prev) {
        if (node->prev->next == node)
            node->prev->next = node->next;
        node->prev = 0;
    }
    if (node->next) {
        if (node->next->prev == node)
            node->next->prev = node->prev;
        node->next = 0;
    }
    if (ie)
        EI();
}

extern "C" void broadcastEvent__Q29gt2k_menu6ObjectPv(MenuObject *node, void *msg)
{
    int ie = disableInterrupts();
    broadcastMenuEventRecursive(node, msg);
    if (ie)
        EI();
}

extern "C" void broadcastMenuEventRecursive(MenuObject *node, void *msg)
{
    node->onEvent(msg);
    if (node->first) {
        for (MenuObject *child = node->first; child; child = child->next)
            broadcastMenuEventRecursive(child, msg);
    }
}

extern "C" void visit__Q29gt2k_menu6ObjectPFvPQ29gt2k_menu6ObjectPvT2T2_vPvT2T2(MenuObject *node, void (*fn)(MenuObject *, void *, void *, void *), void *userData0, void *userData1, void *userData2)
{
    visitMenuObjectsRecursive(node, fn, userData0, userData1, userData2);
}

extern "C" void visitMenuObjectsRecursive(MenuObject *node, void (*fn)(MenuObject *, void *, void *, void *), void *userData0, void *userData1, void *userData2)
{
    fn(node, userData0, userData1, userData2);
    if (node->first) {
        for (MenuObject *child = node->first; child; child = child->next)
            visitMenuObjectsRecursive(child, fn, userData0, userData1, userData2);
    }
}

extern "C" void markDead__Q29gt2k_menu6Object(MenuObject *node)
{
    if (!node->state)
        node->state = 1;
}

extern "C" void *__Q29gt2k_menu10RootObject(MenuObjectRaw *root)
{
    __Q29gt2k_menu6Object(root);
    root->paused = 0;
    root->vtable = menuRootDispatch;
    return root;
}

extern "C" void _$_Q29gt2k_menu10RootObject(MenuObjectRaw *root, int flags)
{
    root->vtable = menuRootDispatch;
    clear__Q29gt2k_menu10RootObject((MenuObject *)root);
    _$_Q29gt2k_menu6Object(root, 0);
    if (flags & 1)
        __dl__Q29gt2k_menu6ObjectPv(root);
}

extern "C" void deleteMenuObjectTree(MenuObject *node)
{
    if (node->next) {
        deleteMenuObjectTree(node->next);
        node->next = 0;
    }
    if (node->first) {
        deleteMenuObjectTree(node->first);
        node->first = 0;
    }
    if (node)
        node->destroy(3);
}

extern "C" void clear__Q29gt2k_menu10RootObject(MenuObject *root)
{
    if (root->first) {
        int ie = disableInterrupts();
        deleteMenuObjectTree(root->first);
        root->first = 0;
        if (ie)
            EI();
    }
}

extern "C" void onUpdate__Q29gt2k_menu10RootObject(MenuObjectRaw *root)
{
    if (!root->paused) {
        int ie = disableInterrupts();
        if (root->first)
            updateMenuObjectTree(root, (MenuObject *)root, root->first);
        if (ie)
            EI();
    }
}

extern "C" void updateMenuObjectTree(MenuObjectRaw *root, MenuObject *parent, MenuObject *node)
{
    do {
        MenuObject *next = node->next;
        if (node->state == 0) {
            node->update();
            if (node->first)
                updateMenuObjectTree(root, node, node->first);
        } else if (node->state == 1) {
            node->state = 2;
        } else if (node->state == 2) {
            node->state = 3;
        } else if (node->state == 3) {
            unlinkAndDeleteMenuObject(node);
        }
        node = next;
    } while (node);
}

extern "C" void drawTree__Q29gt2k_menu10RootObject(MenuObject *root)
{
    if (root->first)
        drawMenuObjectTree(root, root->first);
}

extern "C" void drawMenuObjectTree(MenuObject *root, MenuObject *node)
{
    do {
        if (!node->state) {
            node->draw();
            if (node->first)
                drawMenuObjectTree(root, node->first);
        }
        node = node->next;
    } while (node);
}

extern "C" MenuObject **collectVisibleMenuObjects(MenuObject *root, MenuObject **out, MenuObject *node)
{
    while (node) {
        if (!node->state) {
            if (node->isVisible()) {
                *out++ = node;
                if (node->first)
                    out = collectVisibleMenuObjects(root, out, node->first);
            }
        }
        node = node->next;
    }
    return out;
}

extern "C" int compareMenuObjectPriority(const void *lhs, const void *rhs)
{
    const MenuObject *oa = *(const MenuObject *const *)lhs;
    const MenuObject *ob = *(const MenuObject *const *)rhs;
    if (oa->priority < ob->priority)
        return -1;
    if (oa->priority > ob->priority)
        return 1;
    return 0;
}

extern "C" void onDraw__Q29gt2k_menu10RootObject(MenuObject *root)
{
    if (!root->first)
        return;
    int cap = countAlive__Q29gt2k_menu10RootObject(root);
    MenuObject **buf = (MenuObject **)__builtin_alloca(cap * sizeof(MenuObject *));
    MenuObject **end = collectVisibleMenuObjects(root, buf, root->first);
    int n = end - buf;
    if (n >= 2)
        qsort(buf, n, 4, compareMenuObjectPriority);
    for (int i = 0; i < n; ++i)
        buf[i]->draw();
}

extern "C" void unlinkAndDeleteMenuObject(MenuObject *node)
{
    if (!node)
        return;
    int ie = disableInterrupts();
    if (node->parent) {
        if (node->parent->first == node)
            node->parent->first = node->next;
        if (node->parent->last == node)
            node->parent->last = node->prev;
    }
    if (node->prev) {
        if (node->prev->next == node)
            node->prev->next = node->next;
    }
    if (node->next) {
        if (node->next->prev == node)
            node->next->prev = node->prev;
    }
    if (node->first)
        deleteMenuObjectSubtree(node->first);
    if (node)
        node->destroy(3);
    if (ie)
        EI();
}

extern "C" void deleteMenuObjectSubtree(MenuObject *node)
{
    if (node->next)
        deleteMenuObjectSubtree(node->next);
    if (node->first)
        deleteMenuObjectSubtree(node->first);
    if (node)
        node->destroy(3);
}

extern "C" void clearMenuRootTree(MenuObject *root)
{
    clear__Q29gt2k_menu10RootObject(root);
}

extern "C" void _$_Q29gt2k_menu6Object(MenuObjectRaw *object, int flags)
{
    object->vtable = menuObjectDispatch;
    if (flags & 1)
        __dl__Q29gt2k_menu6ObjectPv(object);
}

extern "C" {
void menuObjectOnUpdate(void) {
}

void menuObjectOnDraw(void) {
}

int onEvent__Q29gt2k_menu6Object(void) {
    return 1;
}

void onReserved__Q29gt2k_menu6Objecti(MenuObject *node) {
    markDead__Q29gt2k_menu6Object(node);
}

int countAlive__Q29gt2k_menu10RootObject(MenuObject *root) {
    int count = 0;
    if (root->first) {
        int ie = disableInterrupts();
        count = countAliveFrom__Q29gt2k_menu10RootObjectPQ29gt2k_menu6Object(root, root->first);
        if (ie)
            EI();
    }
    return count;
}

int countAliveFrom__Q29gt2k_menu10RootObjectPQ29gt2k_menu6Object(MenuObject *root, MenuObject *node) {
    int count = 0;
    while (node) {
        if (!node->state) {
            ++count;
            if (node->first)
                count += countAliveFrom__Q29gt2k_menu10RootObjectPQ29gt2k_menu6Object(root, node->first);
        }
        node = node->next;
    }
    return count;
}

int countAll__Q29gt2k_menu10RootObject(MenuObject *root) {
    int count = 0;
    if (root->first) {
        int ie = disableInterrupts();
        count = countAllFrom__Q29gt2k_menu10RootObjectPQ29gt2k_menu6Object(root, root->first);
        if (ie)
            EI();
    }
    return count;
}

int countAllFrom__Q29gt2k_menu10RootObjectPQ29gt2k_menu6Object(MenuObject *root, MenuObject *node) {
    int count = 0;
    do {
        ++count;
        if (node->first)
            count += countAllFrom__Q29gt2k_menu10RootObjectPQ29gt2k_menu6Object(root, node->first);
        node = node->next;
    } while (node);
    return count;
}

void setPaused__Q29gt2k_menu10RootObjecti(MenuObjectRaw *root, int paused) {
    root->paused = paused;
}

void *__tfQ29gt2k_menu10RootObject(void) {
    if (!menuRootTypeInfo[0]) {
        __tfQ29gt2k_menu6Object();
        __rtti_si(menuRootTypeInfo, menuRootTypeName, menuObjectTypeInfo);
    }
    return menuRootTypeInfo;
}

int isAlive__CQ29gt2k_menu6Object(const MenuObjectRaw *node) {
    return node->state == 0;
}

int objectState__CQ29gt2k_menu6Object(const MenuObjectRaw *node) {
    return node->state;
}

float priority__CQ29gt2k_menu6Object(const MenuObjectRaw *node) {
    return node->priority;
}

void addPriority__Q29gt2k_menu6Objectf(MenuObjectRaw *node, float delta) {
    node->priority += delta;
}

void setPriority__Q29gt2k_menu6Objectf(MenuObjectRaw *node, float priority) {
    node->priority = priority;
}

MenuObject *nextSibling__CQ29gt2k_menu6Object(const MenuObjectRaw *node) {
    return node->next;
}

MenuObject *firstChild__CQ29gt2k_menu6Object(const MenuObjectRaw *node) {
    return node->first;
}

MenuObject *parent__CQ29gt2k_menu6Object(const MenuObjectRaw *node) {
    return node->parent;
}

void *__tfQ29gt2k_menu6Object(void) {
    if (!menuObjectTypeInfo[0]) {
        __rtti_user(menuObjectTypeInfo, menuObjectTypeName);
    }
    return menuObjectTypeInfo;
}
}
