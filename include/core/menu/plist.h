#ifndef GT3_CORE_MENU_PLIST_H
#define GT3_CORE_MENU_PLIST_H

#ifdef __GNUG__
#pragma interface
#endif

extern "C" void destroyPCell(void *, int) __asm__("_$_Q29gt2k_menu5pCell");

namespace gt2k_menu {

class pCell {
    friend class pList;

protected:
    pCell *m_next;
    pCell *m_prev;

public:
    pCell() {
        m_prev = 0;
        m_next = 0;
    }
    virtual ~pCell();
    virtual bool operator<(const pCell *other) const;
    virtual bool operator!=(const pCell *other) const;

    pCell *getNext() const;
    pCell *getPrev() const;
#ifndef PLIST_OWNER
    pCell *nextLink() const { return m_next; }
#endif
    void resetLinks();
};

#ifdef PLIST_OWNER
inline void pCell::resetLinks() {
    m_prev = 0;
    m_next = 0;
}

inline pCell *pCell::getNext() const {
    return m_next;
}

inline pCell *pCell::getPrev() const {
    return m_prev;
}
#endif

class pList {
protected:
    pCell *m_head;
    pCell *m_tail;

    void clearFrom(pCell *cell);
    void clearDeleteFrom(pCell *cell);

public:
    pList() {
        m_head = 0;
        m_tail = 0;
    }
    virtual ~pList();

    pList &pushBack(pCell *cell);
    pList &pushFront(pCell *cell);
    pList &insertAt(pCell *cell, int index);
    pList &remove(pCell *cell);
    pList &clear();
    pList &erase(pCell *cell);
    pList &clearDelete();

    int size() const;
    int count(const pCell *cell) const;
    int indexOf(const pCell *cell) const;
    pCell *at(int index) const;
    bool moveTo(pCell *cell, int index);

    virtual void sort(int (*compare)(const void *, const void *));

    pCell *getHead() const;
    pCell *getTail() const;
#ifndef PLIST_OWNER
    pCell *headLink() const { return m_head; }
#endif
};

// Links embedded in the listed object itself.
template <class T>
class Cell : public pCell {
public:
    Cell() {}
    virtual ~Cell() {}
};

template <class T>
class List : public pList {
public:
    List() {}
    virtual ~List() {}
};

#ifndef PLIST_OWNER
// Steps past each object before returning it, so the caller may unlink it.
template <class T>
class ListIterator {
    pCell *m_cell;
    const List<T> *m_list;

public:
    ListIterator(const List<T> *list) : m_cell(list->headLink()), m_list(list) {}
    T *next() {
        pCell *current = m_cell;
        m_cell = current ? current->nextLink() : 0;
        return static_cast<T *>(current);
    }
};
#endif

#ifdef GT3_TRANSITIVE_OWNER
class TransitiveOpList : public pList {
public:
    TransitiveOpList() {}
    virtual ~TransitiveOpList() {}
};
#endif

} // namespace gt2k_menu

#endif
