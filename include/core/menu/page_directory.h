#ifndef GT3_CORE_MENU_PAGE_DIRECTORY_H
#define GT3_CORE_MENU_PAGE_DIRECTORY_H

namespace gt2k_menu {

struct PageEntry {
    char name[64];
    short type;
    unsigned short flags;
    char next[64];
};

class PageDirectory {
public:
    void *buffer;
    PageEntry *current;
    char path[64];
    char currentName[64];
    char nextOverride[64];
    int state;
    PageDirectory();
    PageEntry *currentEntry() const { return current; }
    int load(const char *file);
    void release();
    void reset();
    void clearSelection();
    PageEntry *find(const char *name) const;
    int select(const char *name);
    void updatePath();
    int hasNext() const;
    const char *nextName() const;
    void setNextOverride(const char *name);
    int isHorizontal() const;
    int wrapsSelection() const;
    int isTypeOne() const;
    int isNextTypeOne() const;
    const char *formatPath(int index);
    const char *formatFirstPath();
    const char *formatCurrentPath();
    const char *formatNextPath();
    int findIndex(const char *name) const;
};

struct PageTreeNode {
    unsigned char nodeHeader[0x144];
    int childCount;
    PageTreeNode **children;
};

PageTreeNode *findInDir(const PageDirectory *dir, const char *name);

} // namespace gt2k_menu
#endif
