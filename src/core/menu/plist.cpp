#pragma implementation "plist.h"
#define PLIST_OWNER
#include "core/menu/plist.h"

#include <stdlib.h>

namespace gt2k_menu {

pCell::~pCell() {
    if (m_next != 0) {
        m_next->m_prev = m_prev;
    }
    if (m_prev != 0) {
        m_prev->m_next = m_next;
    }
    m_next = 0;
    m_prev = 0;
}

bool pCell::operator<(const pCell *other) const {
    return this < other;
}

bool pCell::operator!=(const pCell *other) const {
    return this != other;
}

pList::~pList() {
    clearDelete();
}

pList &pList::pushBack(pCell *cell) {
    if (cell == 0) {
        return *this;
    }
    if (m_tail != 0) {
        m_tail->m_next = cell;
        cell->m_prev = m_tail;
    } else {
        m_head = cell;
    }
    m_tail = cell;
    return *this;
}

pList &pList::pushFront(pCell *cell) {
    if (cell == 0) {
        return *this;
    }
    if (m_head != 0) {
        m_head->m_prev = cell;
        cell->m_next = m_head;
    } else {
        m_tail = cell;
    }
    m_head = cell;
    return *this;
}

pList &pList::insertAt(pCell *cell, int index) {
    if (cell != 0) {
        int i = 1;
        if (index == 0) {
            pushFront(cell);
        } else {
            pCell *cur = m_head;
            for (; i < index && cur->m_next != 0; ++i) {
                cur = cur->m_next;
            }
            if (cur->m_next != 0) {
                cur->m_next->m_prev = cell;
            }
            cell->m_next = cur->m_next;
            cell->m_prev = cur;
            cur->m_next = cell;
        }
    }
    return *this;
}

pList &pList::remove(pCell *cell) {
    if (cell == 0) {
        return *this;
    }
    if (cell == m_head) {
        m_head = cell->m_next;
    }
    if (cell == m_tail) {
        m_tail = cell->m_prev;
    }
    if (cell->m_next != 0) {
        cell->m_next->m_prev = cell->m_prev;
    }
    if (cell->m_prev != 0) {
        cell->m_prev->m_next = cell->m_next;
    }
    cell->m_next = 0;
    cell->m_prev = 0;
    return *this;
}

pList &pList::clear() {
    clearFrom(m_head);
    return *this;
}

void pList::clearFrom(pCell *cell) {
    if (cell != 0) {
        clearFrom(cell->m_next);
        remove(cell);
    }
}

pList &pList::erase(pCell *cell) {
    remove(cell);
    delete cell;
    return *this;
}

pList &pList::clearDelete() {
    clearDeleteFrom(m_head);
    return *this;
}

void pList::clearDeleteFrom(pCell *cell) {
    if (cell != 0) {
        clearDeleteFrom(cell->m_next);
        erase(cell);
    }
}

int pList::size() const {
    int count = 0;
    for (pCell *c = m_head; c != 0; c = c->m_next) {
        ++count;
    }
    return count;
}

int pList::count(const pCell *target) const {
    int found = 0;
    for (pCell *c = m_head; c != 0; c = c->m_next) {
        if (c == target) {
            ++found;
        }
    }
    return found;
}

int pList::indexOf(const pCell *target) const {
    int index = 0;
    for (pCell *c = m_head; c != 0; c = c->m_next, ++index) {
        if (c == target) {
            return index;
        }
    }
    return -1;
}

pCell *pList::at(int index) const {
    pCell *c = m_head;
    for (int i = 0; c != 0 && i != index; ++i) {
        c = c->m_next;
    }
    return c;
}

bool pList::moveTo(pCell *cell, int index) {
    if (index < 0 || index >= size()) {
        return false;
    }
    remove(cell);
    insertAt(cell, index);
    return true;
}

void pList::sort(int (*compare)(const void *, const void *)) {
    int n = size();
    pCell **items = (pCell **)__builtin_alloca(n * sizeof(pCell *));
    int i;
    for (i = 0; i < n; ++i) {
        items[i] = at(i);
    }
    clear();
    qsort(items, n, sizeof(pCell *), compare);
    for (i = 0; i < n; ++i) {
        pushBack(items[i]);
    }
}

pCell *pList::getTail() const {
    return m_tail;
}

pCell *pList::getHead() const {
    return m_head;
}

} // namespace gt2k_menu
