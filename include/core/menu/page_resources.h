#ifndef GT3_CORE_MENU_PAGE_RESOURCES_H
#define GT3_CORE_MENU_PAGE_RESOURCES_H

namespace gt2k_menu {

struct ResourceGroup;
struct ResourceItem;

struct ResourceChild {
    char name[64];
    int flags;
    unsigned char pad[104 - 68];
    void *data;
};

struct PageRecord { const char *name; int fields[5]; };
struct PageValue { const char *name; int value; };
struct PageLink { const char *name; void *target; };

template<class T>
struct PageTable {
    T *entries;
    int count;
    int param;
};

class PageResources {
public:
    void *owner;
    void *buffer;
    void *page;
    char path[64];
    void *group;
    void *selection;
    int pushedCommand;
    int pageArg;
    int transitionMode;
    PageTable<PageRecord> records;
    PageTable<PageValue> values;
    PageTable<PageLink> links;
    PageResources(void *parent);
    void reset();
    void resetArgs();
    void release();
    int reload(const char *file);
    int load(const char *file);
    int loadIfChanged(const char *file);
    int selectPage(const char *name, int arg) __asm__("selectPage__Q29gt2k_menu16PageResourcesPmbPCci");
    ResourceGroup *findGroup(const char *name) const;
    ResourceGroup *hiddenGroup() const;
    ResourceChild *child(const char *name) const;
    ResourceChild *hiddenChild(const char *name) const;
    ResourceItem *groupItem(const char *name, const char *groupName) const;
    void *childData(const ResourceChild *entry) const;
    void *findItem(const char *name) const;
    PageRecord *findRecord(const char *name) const;
    PageValue *findValue(const char *name) const;
    PageLink *findLink(const char *name) const;
    void setRecords(PageRecord *data, int count, int param);
    void setValues(PageValue *data, int count, int param);
    void setLinks(PageLink *data, int count, int param);
    int argument() const { return pageArg; }
    int valuesParam() const { return values.param; }
    int linksParam() const { return links.param; }
};

} // namespace gt2k_menu
#endif
