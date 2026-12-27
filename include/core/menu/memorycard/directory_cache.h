#ifndef GT3_CORE_MENU_MEMORYCARD_DIRECTORY_CACHE_H
#define GT3_CORE_MENU_MEMORYCARD_DIRECTORY_CACHE_H

namespace gt2k_menu {

class MemorycardDirectoryCache {
public:
    struct Page {
        int number;
        int count;
        int lastUse;
        void *entries;
    };
    Page *m_pages;
    int m_capacity;
    int m_pageSize;
    int m_clock;
    int m_port;
    char m_path[68];
    int m_error;

    MemorycardDirectoryCache(int total, int pageSize);
    void setPort(int port) { m_port = port; }
    void reset();
    Page *find(int number);
    Page *acquire();
};

} // namespace gt2k_menu

#endif
