#define GT3_TRANSITIVE_OWNER 1
#include "core/menu/interrupt_lock.h"
#include "core/menu/menu_command.h"
#include "core/menu/menu_spring.h"
#include "core/menu/object.h"
#include "core/menu/plist.h"
#include "core/system/heap_operations.h"
#include "core/system/virtual_slot.h"
#include "core/menu/menu_vtable_slots.h"

void *currentMenuHeapAddress();
void *allocateMenuMemory(unsigned int size);
void releaseMenuMemory(void *memory);

extern "C" {
void step__Q29gt2k_menu8OperatorPQ29gt2k_menu10Transitive(void *, void *);
void init__Q29gt2k_menu8OperatorPCQ29gt2k_menu11MenuCommandi(void *, const void *, int);
void destroyMenuListBase(void *, int) __asm__("_$_Q29gt2k_menu5pList");
void *drawableTypeInfoFn(void) __asm__("__tfQ29gt2k_menu8Drawable");
void *pListTypeInfoFn(void) __asm__("__tfQ29gt2k_menu5pList");
void *pCellTypeInfoFn(void) __asm__("__tfQ29gt2k_menu5pCell");
extern int __tiQ29gt2k_menu8Drawable[3];
}

extern const VirtualSlot transitiveVtable[9] __asm__("_vt$Q29gt2k_menu10Transitive");
extern const VirtualSlot transitiveListDispatch[3];
extern const VirtualSlot operatorHolderDispatch[4];
extern const VirtualSlot operatorCellDispatch[4];
extern "C" const gt2k_menu::MenuCommand defaultMenuScript[2];
extern const int operatorHolderBases[4];

__asm__(".comm __tiQ29gt2k_menu10Transitive,12,8");
extern int transitiveTypeInfo[3] __asm__("__tiQ29gt2k_menu10Transitive");

extern int cellBaseType[2] __asm__("__tiQ29gt2k_menu5pCell");
__asm__(".comm __tiQ29gt2k_menu5pList,8,8");
extern int listBaseType[2] __asm__("__tiQ29gt2k_menu5pList");
extern int operatorBaseType[2] __asm__("__tiQ29gt2k_menu8Operator");
__asm__(".comm __tiQ29gt2k_menut4Cell1ZQ29gt2k_menu14OperatorHolder,12,8");

extern int operatorCellTypeInfo[4] __asm__("__tiQ29gt2k_menut4Cell1ZQ29gt2k_menu14OperatorHolder");
__asm__(".comm __tiQ29gt2k_menu14OperatorHolder,16,8");

extern int operatorHolderTypeInfo[4] __asm__("__tiQ29gt2k_menu14OperatorHolder");
__asm__(".comm __tiQ29gt2k_menu12OperatorList,12,8");

extern int operatorListTypeInfo[4] __asm__("__tiQ29gt2k_menu12OperatorList");

struct ListCell {
    ListCell *next;
    ListCell *prev;
    const void *vtable;
    void initCell() {
        prev = 0;
        vtable = operatorCellDispatch;
        next = 0;
    }
};

struct OperatorBase {
    int f0;
    int f4;
    int pc;
    int loop0;
    int loop1;
    int f14;
    int f18;
    int f1c;
    int f20;
    int f24;
    void initOp() {
        f0 = 0;
        pc = 0;
        loop0 = -128;
        loop1 = -128;
        f14 = 0;
        f18 = 0;
        f1c = 0;
        f20 = 0;
        f24 = 0;
    }
};

struct OperatorHolder : OperatorBase, ListCell {
    int id;
};

struct OperatorList {
    ListCell *head;
    ListCell *tail;
    const void *vtable;
    void initList() {
        head = 0;
        tail = 0;
        vtable = transitiveListDispatch;
    }
    void destroyList() {
        vtable = transitiveListDispatch;
        destroyMenuListBase(this, 2);
    }
    gt2k_menu::pList *asPList() {
        return reinterpret_cast<gt2k_menu::pList *>(this);
    }
    const gt2k_menu::pList *asPList() const {
        return reinterpret_cast<const gt2k_menu::pList *>(this);
    }
};

struct OperatorIter {
    ListCell *cur;
    OperatorList *list;
    OperatorIter(OperatorList *l) : cur(l->head), list(l) {}
    OperatorHolder *next(OperatorIter *slot) {
        ListCell *cell = cur;
        slot->cur = cell ? cell->next : 0;
        return static_cast<OperatorHolder *>(cell);
    }
};

static inline OperatorList *transitiveOps(gt2k_menu::Transitive *obj) {
    return reinterpret_cast<OperatorList *>(&obj->m_ops);
}

extern "C" void resetTransitiveScript(gt2k_menu::Transitive *obj);
extern "C" int startTransitiveScript(gt2k_menu::Transitive *obj, const void *script);
extern "C" void destroyOperatorCell(ListCell *cell, int flags);
extern "C" void *operatorCellTypeInfoFn(void);
extern "C" void *operatorBaseTypeInfoFn(void);

extern "C" void *allocTransitiveOperator(unsigned int size) {
    void *mem = pdistdAllocatorAllocate(currentMenuHeapAddress(), size, 16);
    if (!mem)
        pdistdAllocatorDebug(static_cast<PdiDebugHeap *>(currentMenuHeapAddress()));
    return mem;
}

extern "C" void *allocTransitiveObject(unsigned int size) {
    return allocateMenuMemory(size);
}

extern "C" void freeTransitiveOperator(void *ptr) {
    pdistdAllocatorFree(currentMenuHeapAddress(), ptr);
}

extern "C" void freeTransitiveObject(void *arg) {
    releaseMenuMemory(arg);
}

namespace gt2k_menu {

Transitive::Transitive() {
    m_ordered = 0;
    m_active = 1;
}

Transitive::~Transitive() {
    resetTransitiveScript(this);
}

} // namespace gt2k_menu

extern "C" int startTransitiveScript(gt2k_menu::Transitive *obj, const void *script) {
    if (!script)
        return -1;
    int id = obj->m_ordered;
    obj->m_ordered = id + 1;
    OperatorHolder *holder = (OperatorHolder *)allocTransitiveOperator(sizeof(OperatorHolder));
    holder->initOp();
    holder->initCell();
    holder->vtable = operatorHolderDispatch;
    holder->id = id;
    init__Q29gt2k_menu8OperatorPCQ29gt2k_menu11MenuCommandi(holder, script, id);
    step__Q29gt2k_menu8OperatorPQ29gt2k_menu10Transitive(holder, obj);
    transitiveOps(obj)->asPList()->pushBack(reinterpret_cast<gt2k_menu::pCell *>(static_cast<ListCell *>(holder)));
    return id;
}

extern "C" OperatorHolder *findTransitiveOperatorById(OperatorList *list, int id) {
    OperatorIter iter(list);
    OperatorIter *slot = &iter;
    OperatorHolder *holder;
    while ((holder = iter.next(slot)) != 0) {
        if (holder->id == id)
            return holder;
    }
    return 0;
}

extern "C" OperatorHolder *transitiveOperatorAt(gt2k_menu::Transitive *obj, int index) {
    return static_cast<OperatorHolder *>(
        reinterpret_cast<ListCell *>(transitiveOps(obj)->asPList()->at(index)));
}

extern "C" void rewindTransitiveOperators(gt2k_menu::Transitive *obj) {
    OperatorIter iter(transitiveOps(obj));
    OperatorIter *slot = &iter;
    OperatorHolder *holder;
    while ((holder = iter.next(slot)) != 0)
        holder->pc = 0;
}

extern "C" void removeTransitiveOperatorById(gt2k_menu::Transitive *obj, int id) {
    OperatorIter iter(transitiveOps(obj));
    OperatorIter *slot = &iter;
    OperatorHolder *holder;
    while ((holder = iter.next(slot)) != 0) {
        if (holder->id == id) {
            transitiveOps(obj)->asPList()->erase(
                reinterpret_cast<gt2k_menu::pCell *>(static_cast<ListCell *>(holder)));
            return;
        }
    }
}

extern "C" void resetTransitiveScript(gt2k_menu::Transitive *obj) {
    int enabled = disableInterrupts();
    OperatorIter iter(transitiveOps(obj));
    OperatorIter *slot = &iter;
    OperatorHolder *holder;
    while ((holder = iter.next(slot)) != 0)
        transitiveOps(obj)->asPList()->erase(
            reinterpret_cast<gt2k_menu::pCell *>(static_cast<ListCell *>(holder)));
    if (enabled)
        EI();
}

namespace gt2k_menu {

void Transitive::onUpdate() {
    if (!m_active)
        return;
    OperatorIter iter(transitiveOps(this));
    OperatorIter *slot = &iter;
    for (;;) {
        ::OperatorHolder *holder = iter.next(slot);
        if (!holder)
            return;
        step__Q29gt2k_menu8OperatorPQ29gt2k_menu10Transitive(holder, this);
        if (m_state) {
            m_active = 0;
            return;
        }
    }
}

int Transitive::onScript(int script) {
    const void *cmd = reinterpret_cast<const void *>(script);
    if (!cmd)
        cmd = defaultMenuScript;
    return startTransitiveScript(this, cmd);
}

void Transitive::onScaleHook() {
}

void Transitive::onStartHook() {
}

void Transitive::onEndHook() {
}

} // namespace gt2k_menu

extern "C" void destroyOperatorList(OperatorList *list, int flags) {
    list->vtable = transitiveListDispatch;
    destroyMenuListBase(list, flags);
}

void deactivateTransitive(unsigned int param_0) {
    reinterpret_cast<gt2k_menu::Transitive *>(param_0)->m_active = 0;
}

extern "C" void activateTransitive(gt2k_menu::Transitive *obj) {
    obj->m_active = 1;
}

extern "C" const gt2k_menu::MenuCommand defaultMenuScript[2] __attribute__((aligned(8))) = {
    { gt2k_menu::MenuCommand::Wait, { 0 }, 0, 0, { 0.15f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f }, 1 },
    { gt2k_menu::MenuCommand::Kill, { 0 }, 0, 0, { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f }, 1 },
};

extern "C" {
void slot___tfQ29gt2k_menu10Transitive() __asm__("__tfQ29gt2k_menu10Transitive");
void slot__$_Q29gt2k_menu10Transitive() __asm__("_$_Q29gt2k_menu10Transitive");
void slot_operatorListTypeInfoFn() __asm__("operatorListTypeInfoFn");
void slot_destroyOperatorList() __asm__("destroyOperatorList");
void slot_sort_pList() __asm__("sort__Q29gt2k_menu5pListPFPCvPCv_i");
void slot_operatorHolderTypeInfoFn() __asm__("operatorHolderTypeInfoFn");
void slot_destroyOperatorHolder() __asm__("destroyOperatorHolder");
void slot___lt__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell() __asm__("__lt__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell");
void slot___ne__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell() __asm__("__ne__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell");
void slot_operatorCellTypeInfoFn() __asm__("operatorCellTypeInfoFn");
void slot_destroyOperatorCell() __asm__("destroyOperatorCell");
}

const VirtualSlot transitiveVtable[9] __attribute__((aligned(8))) = {
    VIRTUAL_SLOT(__tfQ29gt2k_menu10Transitive),
    VIRTUAL_SLOT(_$_Q29gt2k_menu10Transitive),
    VIRTUAL_SLOT(onUpdate__Q29gt2k_menu10Transitive),
    VIRTUAL_SLOT(onDraw__Q29gt2k_menu8Drawable),
    VIRTUAL_SLOT(onEvent__Q29gt2k_menu6Object),
    VIRTUAL_SLOT(onReserved__Q29gt2k_menu10Transitivei),
    VIRTUAL_SLOT(onTransitiveSlot6__Q29gt2k_menu10Transitive),
    VIRTUAL_SLOT(onStartHook__Q29gt2k_menu10Transitive),
    VIRTUAL_SLOT(onEndHook__Q29gt2k_menu10Transitive),
};

extern const VirtualSlot transitiveListDispatch[3] __attribute__((aligned(8))) = {
    VIRTUAL_SLOT(operatorListTypeInfoFn),
    VIRTUAL_SLOT(destroyOperatorList),
    VIRTUAL_SLOT(sort_pList),
};
__asm__(".globl _vt$Q29gt2k_menu16TransitiveOpList\n"
        "_vt$Q29gt2k_menu16TransitiveOpList = transitiveListDispatch\n");

extern const VirtualSlot operatorHolderDispatch[4] __attribute__((aligned(8))) = {
    { -40, 0, slot_operatorHolderTypeInfoFn },
    { -40, 0, slot_destroyOperatorHolder },
    VIRTUAL_SLOT(__lt__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell),
    VIRTUAL_SLOT(__ne__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell),
};

extern const VirtualSlot operatorCellDispatch[4] __attribute__((aligned(8))) = {
    VIRTUAL_SLOT(operatorCellTypeInfoFn),
    VIRTUAL_SLOT(destroyOperatorCell),
    VIRTUAL_SLOT(__lt__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell),
    VIRTUAL_SLOT(__ne__CQ29gt2k_menu5pCellPCQ29gt2k_menu5pCell),
};

extern const char transitiveTypeName[] = "Q29gt2k_menu10Transitive";
extern const char operatorListAliasName[] = "Q29gt2k_menu12OperatorList";
extern const char operatorListTypeName[] = "Q29gt2k_menut4List1ZQ29gt2k_menu14OperatorHolder";
extern const char operatorHolderTypeName[] = "Q29gt2k_menu14OperatorHolder";
extern const int operatorHolderBases[4] __attribute__((aligned(8))) = {
    reinterpret_cast<int>(operatorBaseType),
    0x40000000,
    reinterpret_cast<int>(operatorCellTypeInfo),
    0x40000028,
};
extern const char operatorCellTypeName[] = "Q29gt2k_menut4Cell1ZQ29gt2k_menu14OperatorHolder";
extern const char operatorTypeName[] = "Q29gt2k_menu8Operator";

extern "C" void *transitiveTypeInfoFn(void) __asm__("__tfQ29gt2k_menu10Transitive");
extern "C" void *transitiveTypeInfoFn(void) {
    if (!transitiveTypeInfo[0]) {
        drawableTypeInfoFn();
        __rtti_si(transitiveTypeInfo, transitiveTypeName, __tiQ29gt2k_menu8Drawable);
    }
    return transitiveTypeInfo;
}

extern "C" void *operatorListTypeInfoFn(void) {
    if (!operatorListTypeInfo[0]) {
        pListTypeInfoFn();
        __rtti_si(operatorListTypeInfo, operatorListTypeName, listBaseType);
    }
    return operatorListTypeInfo;
}

extern "C" void destroyOperatorCell(ListCell *cell, int flags) {
    cell->vtable = operatorCellDispatch;
    destroyPCell(cell, flags);
}

extern "C" void *operatorHolderTypeInfoFn(void) {
    if (!operatorHolderTypeInfo[0]) {
        operatorCellTypeInfoFn();
        operatorBaseTypeInfoFn();
        __rtti_class(operatorHolderTypeInfo, operatorHolderTypeName, operatorHolderBases, 2);
    }
    return operatorHolderTypeInfo;
}

extern "C" void destroyOperatorHolder(OperatorHolder *holder, int flags) {
    holder->vtable = operatorHolderDispatch;
    destroyOperatorCell((ListCell *)((char *)holder + 40), 0);
    if (flags & 1)
        freeTransitiveOperator(holder);
}

extern "C" void *operatorCellTypeInfoFn(void) {
    if (!operatorCellTypeInfo[0]) {
        pCellTypeInfoFn();
        __rtti_si(operatorCellTypeInfo, operatorCellTypeName, cellBaseType);
    }
    return operatorCellTypeInfo;
}

extern "C" void *operatorBaseTypeInfoFn(void) {
    if (!operatorBaseType[0]) {
        __rtti_user(operatorBaseType, operatorTypeName);
    }
    return operatorBaseType;
}
