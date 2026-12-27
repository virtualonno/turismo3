#ifndef GT3_CORE_MENU_MEMORYCARD_FILE_LIST_H
#define GT3_CORE_MENU_MEMORYCARD_FILE_LIST_H

#ifdef __GNUG__
#pragma interface
#endif

#include "core/menu/memorycard/file.h"

namespace gt2k_menu {

class MemorycardFileList : public List<MemorycardFile> {
public:
    typedef int (*Score)(void *, MemorycardFile *);

    MemorycardFileList(unsigned count);
    virtual ~MemorycardFileList();
    friend class MemorycardFileIterator;
    MemorycardFile *findByIndex(int index);
    MemorycardFile *findByName(const char *name);
    MemorycardFile *highestScore();
    MemorycardFile *highestEligibleScore();
    bool markDamaged(MemorycardFile *file);
    MemorycardFile *addEntry(MemorycardFile::Entry *entry);
    void walkEntries();
    void recycle(MemorycardFile *file);
    void markStale();
    void removeStale();
    void setPort(int port) { m_port = port; }
    void resetPool();
    bool hasSpace() const;
    void setScore(Score score, void *context);

private:
    struct Block { Block *next; };
    Block *m_pool;
    unsigned m_stride;
    int m_capacity;
    Block *m_free;
    Score m_score;
    void *m_context;
    int m_port;
};

} // namespace gt2k_menu

#endif
