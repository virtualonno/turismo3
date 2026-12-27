#include "gt3/compiler.h"
#include "core/menu/find_named.h"
#include "core/menu/item_state.h"
#include "core/menu/object.h"
#include "core/menu/page_resources.h"
#include "core/menu/page_resources_builder.h"
#include "core/menu/resource_group.h"
#include "core/system/audio_rpc.h"
#include "core/system/pdistd_heap.h"
#include "core/menu/operator_base.h"
#include "core/menu/operator_list.h"
#include "core/menu/button_cell_type.h"
#include "core/menu/smart_index_double_range.h"

struct DatabaseIoContext;
struct PmbRoot;

extern int garageNamesMatch(const char *a, const char *b);

extern "C" {
extern DatabaseIoContext databaseIoContext;
void *readDatabaseFile(const char *path, void *memory, int size, int flags, DatabaseIoContext *context);
void relocatePmbRoot__FPcP7PmbRoot(char *base, PmbRoot *root);
void attachMenuObjectByPriority(gt2k_menu::Object *child, gt2k_menu::Object *parent);
void startTransitiveScript(gt2k_menu::Object *obj, const void *cmds);
}

namespace gt2k_menu {

struct ResourceItem {
    char name[64];
};

struct ResourcePage {
    char name[64];
    int itemCount;
    ResourceItem **items;
    int groupCount;
    ResourceGroup **groups;
};

struct PageResourcePmbPage {
    unsigned char pad00[0x48];
    int groupCount;
    ResourceGroup **groups;
};

struct PmbHeader {
    int pageCount;
    PageResourcePmbPage **pages;
};

struct PageResourcesPmb {
    void *owner;
    PmbHeader *buffer;
    PageResourcePmbPage *page;
    char path[64];
    ResourceGroup *group;
    void *selection;
    int field84;
    int pageArg;
    int field92;

    int load(const char *file);
    int selectPage(const char *name, int arg);
};

struct PmbGroupNode {
    unsigned char pad00[0x40];
    int itemCount;
    ResourceItem **items;
    int subItemCount;
    ResourceItem **subItems;
};

struct PmbPageNode {
    unsigned char pad00[0x40];
    int itemCount;
    ResourceItem **items;
    int groupCount;
    PmbGroupNode **groups;
};

struct PmbNameHeader {
    const char *name;
};

struct MenuTransitionCmd {
    int opcode;
    int a1;
    int a2;
    int a3;
    float x;
    float y;
    float p0;
    float p1;
    float p2;
    int p3;
    int p4;
    int end;
};

PageResources::PageResources(void *parent) : owner(parent), buffer(0), page(0),
    group(0), selection(0), field84(0), pageArg(0), transitionMode(0) {
    records.entries = 0;
    records.count = 0;
    records.param = 0;
    values.entries = 0;
    values.count = 0;
    values.param = 0;
    links.entries = 0;
    links.count = 0;
    links.param = 0;
    path[0] = 0;
}

void PageResources::reset() {
    page = 0;
    path[0] = 0;
    group = 0;
    selection = 0;
    pageArg = 0;
    transitionMode = 0;
}

void PageResources::resetArgs() {
    pageArg = 0;
    transitionMode = 0;
}

int PageResources::loadIfChanged(const char *file) {
    if (garageNamesMatch(file, path))
        return 1;
    int ret = reload(file);
    strcpy(path, file);
    return ret;
}

int PageResources::reload(const char *file) {
    release();
    return load(file);
}

int PageResources::load(const char *file) {
    char *buf = reinterpret_cast<char *>(readDatabaseFile(file, 0, 0, 1, &databaseIoContext));
    if (!buf) {
        return 0;
    }
    buffer = buf;
    relocatePmbRoot__FPcP7PmbRoot(buf, reinterpret_cast<PmbRoot *>(buf));
    return 1;
}

void PageResources::release() {
    void *old = buffer;
    if (old) {
        buffer = 0;
        pdistd::free(old);
    }
}

void PageResources::setRecords(PageRecord *data, int count, int param) {
    records.entries = data;
    records.count = count;
    records.param = param;
}

void PageResources::setValues(PageValue *data, int count, int param) {
    values.entries = data;
    values.count = count;
    values.param = param;
}

void PageResources::setLinks(PageLink *data, int count, int param) {
    links.entries = data;
    links.count = count;
    links.param = param;
}

int PageResourcesPmb::selectPage(const char *name, int arg) {
    PmbHeader *hdr = buffer;
    ResourcePage **foundPage = findNamed(reinterpret_cast<ResourcePage **>(hdr->pages), hdr->pageCount, name);
    if (foundPage) {
        PageResourcePmbPage *pg = reinterpret_cast<PageResourcePmbPage *>(*foundPage);
        page = pg;
        pageArg = arg;
        ResourceGroup **foundGroup = findNamed(pg->groups, pg->groupCount, "defaultLayer");
        if (!foundGroup) {
            return 0;
        }
        group = *foundGroup;
        field92 = 0;
        return 1;
    }
    page = 0;
    return 0;
}

} // namespace gt2k_menu

void clearSliderWidgetField92(unsigned int param_0) {
    *(unsigned int *)(unsigned char *)(param_0 + 92) = 0;
    return;
}

namespace gt2k_menu {

ResourceGroup *PageResources::findGroup(const char *name) const {
    ResourceGroup *result;
    if (name) {
        ResourcePage *data = static_cast<ResourcePage *>(page);
        ResourceGroup **match = findNamed(data->groups, data->groupCount, name);
        result = 0;
        if (match)
            result = *match;
    } else {
        result = 0;
    }
    return result;
}

ResourceGroup *PageResources::hiddenGroup() const {
    return findGroup("hidden");
}

ResourceChild *findChild(const char *name, const ResourceGroup *group);

ResourceChild *PageResources::child(const char *name) const {
    if (!group)
        return 0;
    return findChild(name, static_cast<ResourceGroup *>(group));
}

ResourceChild *findChild(const char *name, const ResourceGroup *group) {
    ResourceChild **match = findNamed(group->children, group->childCount, name);
    if (match)
        return *match;
    return 0;
}

ResourceItem *findGroupItem(const char *name, const ResourceGroup *group) {
    ResourceItem **match = findNamed(group->items, group->itemCount, name);
    if (match)
        return *match;
    return 0;
}

ResourceItem *PageResources::groupItem(const char *name, const char *groupName) const {
    if (!page)
        return 0;
    ResourceGroup *scope = groupName ? findGroup(groupName) : static_cast<ResourceGroup *>(group);
    if (!scope)
        return 0;
    return findGroupItem(name, scope);
}

void *PageResources::findItem(const char *name) const {
    if (!page)
        return 0;
    ResourcePage *data = static_cast<ResourcePage *>(page);
    ResourceItem **match = findNamed(data->items, data->itemCount, name);
    if (match)
        return *match;
    return 0;
}

} // namespace gt2k_menu

ee_u64 findPageChildItem(unsigned int param_0) {
    unsigned int val_1;

    val_1 = *(unsigned int *)(unsigned char *)(param_0 + 8);
    if (val_1 == 0) {
        return 0;
    }
    if ((ee_s64)(int)*(unsigned int *)(unsigned char *)(val_1 + 64) >= 1) {
        return (int)*(unsigned int *)*(unsigned char * *)(unsigned char *)(val_1 + 68);
    }
    return 0;
}

namespace gt2k_menu {

ResourceChild *PageResources::hiddenChild(const char *name) const {
    ResourceGroup *scope = hiddenGroup();
    if (scope)
        return findChild(name, scope);
    return 0;
}

} // namespace gt2k_menu

struct PageItemResourceFlag {
    unsigned char _pad_0[64];
    unsigned int f_40;
    unsigned char _pad_44[28];
    unsigned int f_60;
};

unsigned int findPageItemResourceTexture(unsigned int param_0, unsigned int param_1) {
    struct PageItemResourceFlag *val_1;
    unsigned int val_2;

    val_1 = (struct PageItemResourceFlag *)param_1;
    if (((ee_u64)val_1->f_40 & 1) != 0) {
        val_2 = *(unsigned int *)(unsigned char *)val_1->f_60 << 3;
        return *(unsigned int *)(*(unsigned char * *)(unsigned char *)(param_0 + 4) + 12) + val_2;
    }
    return 0;
}

namespace gt2k_menu {

void *PageResources::childData(const ResourceChild *entry) const {
    if (entry->flags & 4)
        return entry->data;
    return 0;
}

PageRecord *PageResources::findRecord(const char *name) const {
    if (!records.entries)
        return 0;
    return findNamed(records.entries, records.count, name);
}

PageValue *PageResources::findValue(const char *name) const {
    if (!values.entries)
        return 0;
    return findNamed(values.entries, values.count, name);
}

PageLink *PageResources::findLink(const char *name) const {
    if (!links.entries)
        return 0;
    return findNamed(links.entries, links.count, name);
}

int PageResourcesBuilder::populateGroup(Object *parent) {
    PmbGroupNode *g = reinterpret_cast<PmbGroupNode *>(group);
    if (!g) {
        return 0;
    }
    for (int i = 0; i < g->itemCount; i++) {
        Item *item = createItem(reinterpret_cast<int>(g->items[i]), reinterpret_cast<int>(parent), 0);
        if (item) {
            item->attachTo(parent);
        }
    }
    for (int i = 0; i < g->subItemCount; i++) {
        Item *item = createFromNode(reinterpret_cast<const PmbNamedNode *>(g->subItems[i]), reinterpret_cast<int>(parent), 0);
        if (item) {
            item->attachTo(parent);
        }
    }
    return 1;
}

} // namespace gt2k_menu

gt2k_menu::Object *findNamedPageItem(void *res, const char *name, int flag) {
    gt2k_menu::PageResources *resources = static_cast<gt2k_menu::PageResources *>(res);
    if (resources->page == 0) {
        return 0;
    }
    gt2k_menu::ResourceGroup *group = resources->findGroup(name);
    if (!group) {
        return 0;
    }
    gt2k_menu::Transitive *container = new gt2k_menu::Transitive();
    int i;
    for (i = 0; i < group->childCount; i++) {
        gt2k_menu::Item *item =
            reinterpret_cast<gt2k_menu::PageResourcesBuilder *>(resources)->createItem(
                reinterpret_cast<int>(group->children[i]), reinterpret_cast<int>(container), container);
        if (item) {
            if (flag) {
                attachMenuObjectByPriority(item, container);
            } else {
                item->attachTo(container);
            }
        }
    }
    for (i = 0; i < group->itemCount; i++) {
        gt2k_menu::Item *item =
            reinterpret_cast<gt2k_menu::PageResourcesBuilder *>(resources)->createFromNode(
                reinterpret_cast<const gt2k_menu::PmbNamedNode *>(group->items[i]), reinterpret_cast<int>(container), container);
        if (item) {
            if (flag) {
                attachMenuObjectByPriority(item, container);
            } else {
                item->attachTo(container);
            }
        }
    }
    return container;
}

namespace gt2k_menu {

void PageTransitionState::enterTransition(Transitive *obj) {
    static const MenuTransitionCmd s_enterPageCmds[2] __asm__("_9gt2k_menu$s_enterPageCmds") = {
        { 0x10, 0, 0, 0, 0.0f, 0.0f, 600.0f, 30.0f, 0.5f, 0, 0, 1 },
        { 0x03, 0, 0, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 1 },
    };
    switch (transitionMode) {
    case 0:
        obj->m_posX.setPosition(0.0f);
        obj->m_posY.setPosition(0.0f);
        break;
    case 1:
        obj->m_posX.setPosition(0.0f);
        obj->m_posY.setPosition(-448.0f);
        break;
    case 2:
        obj->m_posX.setPosition(0.0f);
        obj->m_posY.setPosition(448.0f);
        break;
    case 3:
        obj->m_posX.setPosition(-640.0f);
        obj->m_posY.setPosition(0.0f);
        break;
    case 4:
        obj->m_posX.setPosition(640.0f);
        obj->m_posY.setPosition(0.0f);
        break;
    }
    startTransitiveScript(obj, s_enterPageCmds);
}

void PageTransitionState::exitTransition(Object *obj) {
    switch (transitionMode) {
    case 0:
        obj->markDead();
        break;
    case 1: {
        static const MenuTransitionCmd s_exitPageDownCmds[2] __asm__("_9gt2k_menu$s_exitPageDownCmds") = {
            { 0x10, 0, 0, 0, 0.0f, 448.0f, 600.0f, 30.0f, 0.5f, 0, 0, 1 },
            { 0x06, 0, 0, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 1 },
        };
        startTransitiveScript(obj, s_exitPageDownCmds);
        obj->broadcastEvent(0);
        break;
    }
    case 2: {
        static const MenuTransitionCmd s_exitPageUpCmds[2] __asm__("_9gt2k_menu$s_exitPageUpCmds") = {
            { 0x10, 0, 0, 0, 0.0f, -448.0f, 600.0f, 30.0f, 0.5f, 0, 0, 1 },
            { 0x06, 0, 0, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 1 },
        };
        startTransitiveScript(obj, s_exitPageUpCmds);
        obj->broadcastEvent(0);
        break;
    }
    case 3: {
        static const MenuTransitionCmd s_exitPageRightCmds[2] __asm__("_9gt2k_menu$s_exitPageRightCmds") = {
            { 0x10, 0, 0, 0, 640.0f, 0.0f, 600.0f, 30.0f, 0.5f, 0, 0, 1 },
            { 0x06, 0, 0, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 1 },
        };
        startTransitiveScript(obj, s_exitPageRightCmds);
        obj->broadcastEvent(0);
        break;
    }
    case 4: {
        static const MenuTransitionCmd s_exitPageLeftCmds[2] __asm__("_9gt2k_menu$s_exitPageLeftCmds") = {
            { 0x10, 0, 0, 0, -640.0f, 0.0f, 600.0f, 30.0f, 0.5f, 0, 0, 1 },
            { 0x06, 0, 0, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 1 },
        };
        startTransitiveScript(obj, s_exitPageLeftCmds);
        obj->broadcastEvent(0);
        break;
    }
    }
}

Item *PageResourcesBuilder::createItem(int def, int, void *target) {
    int tex = reinterpret_cast<int>(findPageItemResourceTexture__FUiUi(this, reinterpret_cast<const void *>(def)));
    Item *item = new Item(def, tex);
    ItemState *view = reinterpret_cast<ItemState *>(item);
    view->order += static_cast<float>(pageArg) * 100.0f;
    if (target) {
        view->anchor = static_cast<Transitive *>(target);
        view->anchorAxes = 3;
    }
    return item;
}

Item *PageResourcesBuilder::createFromNode(const PmbNamedNode *node, int unused, void *target) {
    const char *name = static_cast<const PmbNameHeader *>(node->image)->name;
    if (!name[0]) {
        return 0;
    }
    PageRecord *rec = findRecord(name);
    Item *item;
    if (rec) {
        typedef Item *(*FactoryFn)(int, PageResourcesBuilder *, int, const PmbNamedNode *, int, int, int, int);
        FactoryFn fn = reinterpret_cast<FactoryFn>(rec->fields[0]);
        item = fn(records.param, this, unused, node, rec->fields[1], rec->fields[2], rec->fields[3], rec->fields[4]);
        if (!item) {
            return 0;
        }
    } else {
        int tex = reinterpret_cast<int>(findPageItemResourceTexture__FUiUi(this, node));
        item = new Item(reinterpret_cast<int>(node), tex);
    }
    ItemState *view = reinterpret_cast<ItemState *>(item);
    view->order += static_cast<float>(pageArg) * 100.0f;
    if (target) {
        view->anchor = static_cast<Transitive *>(target);
        view->anchorAxes = 3;
    }
    return item;
}

ResourceItem *PageResourcesBuilder::findAnyItem(const char *name) const {
    PmbPageNode *pg = reinterpret_cast<PmbPageNode *>(page);
    if (!pg) {
        return 0;
    }
    ResourceItem **found = findNamed(pg->items, pg->itemCount, name);
    if (!found) {
        for (int i = 0; i < pg->groupCount; i++) {
            found = findNamed(pg->groups[i]->items, pg->groups[i]->itemCount, name);
            if (found) {
                break;
            }
            found = findNamed(pg->groups[i]->subItems, pg->groups[i]->subItemCount, name);
            if (found) {
                break;
            }
        }
    }
    return found ? *found : 0;
}

template ResourcePage **findNamed(ResourcePage **, int, const char *);

} // namespace gt2k_menu
