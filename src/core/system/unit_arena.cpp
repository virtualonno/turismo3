#include "core/system/unit_arena.h"

_UnitArenaBase::~_UnitArenaBase() {
    clear();
}

_UnitArenaBase::_UnitArenaBase() {
    m_buffer = 0;
    m_unitSize = 0;
    m_capacity = 0;
    m_freeHead = 0;
    m_usedCount = 0;
    m_freeCount = 0;
}

_UnitArenaBase::_UnitArenaBase(void *buffer, int unitSize, int capacity) {
    m_buffer = buffer;
    m_unitSize = unitSize;
    m_capacity = capacity;
    m_freeHead = 0;
    m_usedCount = 0;
    m_freeCount = 0;
}

void *_UnitArenaBase::clear() {
    void *old = m_buffer;
    m_buffer = 0;
    m_unitSize = 0;
    m_capacity = 0;
    m_freeHead = 0;
    return old;
}

void *_UnitArenaBase::reset(void *buffer, int unitSize, int capacity) {
    void *old = clear();
    m_buffer = buffer;
    m_unitSize = unitSize;
    m_capacity = capacity;
    m_freeHead = 0;
    initPool();
    return old;
}

void *_UnitArenaBase::alloc(int) {
    void *node = m_freeHead;
    m_freeHead = *(void **)node;
    --m_freeCount;
    ++m_usedCount;
    return node;
}

void _UnitArenaBase::free(void *ptr) {
    *(void **)ptr = m_freeHead;
    ++m_freeCount;
    --m_usedCount;
    m_freeHead = ptr;
}

int _UnitArenaBase::getCapacity() const {
    return m_capacity;
}

int _UnitArenaBase::getUsedCount() const {
    return m_usedCount;
}

int _UnitArenaBase::getFreeCount() const {
    return m_freeCount;
}
