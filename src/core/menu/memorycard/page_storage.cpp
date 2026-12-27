#include "core/menu/memorycard/directory_cache.h"
#include "core/menu/memorycard/slots.h"
#include <string.h>
#include "core/system/rtti_runtime.h"

extern "C" {

struct DirectoryPage { int number, count, lastUse; char *entries; };

struct DirectoryStorage {
    DirectoryPage *pages;
    int capacity, pageSize, clock, port;
    char path[68];
    int error;
};

int mcGetDirEntryValid__Fi(int);
int mcSyncGetDir__FiPCcP10McDirEntryii(int, const char *, void *, int, int);
int *acquire__Q29gt2k_menu24MemorycardDirectoryCache(void *);
int *find__Q29gt2k_menu24MemorycardDirectoryCachei(void *, int);

}

namespace gt2k_menu {

MemorycardDirectoryCache::MemorycardDirectoryCache(int total, int pageSize)
    : m_capacity((total + pageSize - 1) / pageSize),
      m_pageSize(pageSize),
      m_port(0) {
    m_path[0] = '\0';
    m_pages = new Page[m_capacity];
    m_clock = 0;
    for (int i = 0; i < m_capacity; ++i) {
        m_pages[i].number = -1;
        m_pages[i].lastUse = 0;
        m_pages[i].count = 0;
        m_pages[i].entries = new unsigned char[m_pageSize * 64];
    }
}

} // namespace gt2k_menu

extern "C" {

void destroyDirectoryCache(DirectoryStorage *storageObj, int flags) {
    for (int i = 0; i < storageObj->capacity; ++i)
        delete[] storageObj->pages[i].entries;
    delete[] storageObj->pages;
    if (flags & 1)
        __builtin_delete(storageObj);
}

}

namespace gt2k_menu {

void MemorycardDirectoryCache::reset() {
    m_clock = 0;
    for (int i = 0; i < m_capacity; ++i) {
        m_pages[i].number = -1;
        m_pages[i].lastUse = 0;
        m_pages[i].count = 0;
    }
}

void setMcDirCachePath(MemorycardDirectoryCache *cache, const char *path) {
    strcpy(cache->m_path, path);
    cache->reset();
}

MemorycardDirectoryCache::Page *MemorycardDirectoryCache::find(int number) {
    for (int i = 0; i < m_capacity; ++i) {
        if (m_pages[i].number == number)
            return &m_pages[i];
    }
    return 0;
}

MemorycardDirectoryCache::Page *MemorycardDirectoryCache::acquire() {
    int oldest = -1;
    Page *victim = 0;
    for (int i = 0; i < m_capacity; ++i) {
        Page *page = &m_pages[i];
        if (page->number < 0) {
            victim = page;
            break;
        }
        int age = m_clock - page->lastUse;
        if (oldest < age) {
            oldest = age;
            victim = page;
        }
    }
    victim->number = -1;
    victim->count = 0;
    victim->lastUse = m_clock - 1;
    return victim;
}

} // namespace gt2k_menu

extern "C" {

int *loadCardDirectoryBlock(int *cardObj, int *block, int index) {
    cardObj[22] = mcSyncGetDir__FiPCcP10McDirEntryii(
        cardObj[4], (char *)(cardObj + 5), (void *)block[3], index * cardObj[2], cardObj[2]);
    int valid = mcGetDirEntryValid__Fi(cardObj[4]);
    if (!valid || cardObj[22])
        return 0;
    block[1] = valid;
    block[0] = index;
    return block;
}

char *findDirectoryEntry(int *slotObj, int index) {
    int number = index / slotObj[2];
    int offset = index % slotObj[2];
    int *block = find__Q29gt2k_menu24MemorycardDirectoryCachei(slotObj, number);
    if (!block)
        block = loadCardDirectoryBlock(slotObj, acquire__Q29gt2k_menu24MemorycardDirectoryCache(slotObj), number);
    if (!block || offset >= block[1])
        return 0;
    if (block[2] != slotObj[3])
        block[2] = ++slotObj[3];
    return (char *)block[3] + offset * 64;
}

}

namespace gt2k_menu {

int MemorycardSlots::takeEvent() {
    int event = m_event;
    m_event = 0;
    return event;
}

int countMcDirCacheEntries(MemorycardDirectoryCache *cache) {
    int total = 0;
    while (findDirectoryEntry((int *)cache, total) != 0) {
        total += cache->m_pageSize;
    }
    if (cache->m_error != 0) {
        return -1;
    }
    if (total == 0) {
        return 0;
    }
    int pageSize = cache->m_pageSize;
    total -= pageSize;
    MemorycardDirectoryCache::Page *page = cache->find(total / pageSize);
    if (page == 0) {
        return -1;
    }
    return total + page->count;
}

} // namespace gt2k_menu
