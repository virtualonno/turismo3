#ifndef GT3_CORE_MENU_MEMORYCARD_FILE_LINK_POOL_H
#define GT3_CORE_MENU_MEMORYCARD_FILE_LINK_POOL_H

namespace gt2k_menu {

struct McFileNode {
    McFileNode *next;
};

// The file list seen as the owner of its free blocks.
struct McFileLinkPool {
    char pad[0x18];
    McFileNode *head;
    McFileNode *popHead();
};

} // namespace gt2k_menu

#endif
