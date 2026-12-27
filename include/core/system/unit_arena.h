#ifndef GT3_CORE_SYSTEM_UNIT_ARENA_H
#define GT3_CORE_SYSTEM_UNIT_ARENA_H

class _UnitArenaBase {
protected:
    void *m_buffer;
    int m_unitSize;
    int m_capacity;
    void *m_freeHead;
    int m_usedCount;
    int m_freeCount;

public:
    virtual ~_UnitArenaBase();
    _UnitArenaBase();
    _UnitArenaBase(void *buffer, int unitSize, int capacity);

    void *clear();
    void *reset(void *buffer, int unitSize, int capacity);
    virtual void initPool() = 0;

    void *alloc(int index = 0) __asm__("alloc__14_UnitArenaBase");
    void free(void *ptr);

    int getCapacity() const;
    int getUsedCount() const;
    int getFreeCount() const;
};

template<unsigned int Alignment>
struct UnitArena : _UnitArenaBase {
    virtual ~UnitArena() {}
    virtual void initPool();
};

#endif
