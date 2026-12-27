#include "core/menu/find_named.h"
#include "core/menu/page_directory.h"
#include "core/system/audio_rpc.h"
#include "core/system/iop_load_module.h"
#include "core/system/pdistd_heap.h"
#include "core/system/pdistd_print_format.h"
#include "core/system/language_info.h"

struct DatabaseIoContext;
extern DatabaseIoContext databaseIoContext;
extern "C" void *readDatabaseFile(const char *path, void *memory, int size, int flags, DatabaseIoContext *context);
struct RelocLevel0;
extern void relocateNodeLevel0(char *base, RelocLevel0 *node);

namespace gt2k_menu {

extern void setDebugText(const char *fmt, ...);

// The unpacked directory file: every page, sorted by name.
struct DirectoryFile {
    int count;
    PageEntry **entries;
};

struct PageTreeRoot {
    unsigned char pad00[0x104];
    int childCount;
    PageTreeNode **children;
};

struct PageDirChild {
    unsigned char pad00[0x100];
    char name[4];
};

struct PageDirNode {
    unsigned char pad00[0x104];
    int childCount;
    PageDirChild **children;
};

extern "C" int garageNamesMatch__FPCcT0(const char *a, const char *b);

PageDirectory::PageDirectory() : buffer(0), current(0), state(0) {
    path[0] = 0;
    currentName[0] = 0;
    nextOverride[0] = 0;
}

int PageDirectory::load(const char *file) {
    char *buf = reinterpret_cast<char *>(readDatabaseFile(file, 0, 0, 1, &databaseIoContext));
    if (!buf) {
        return 0;
    }
    strcpy(path, file);
    buffer = buf;
    relocateNodeLevel0(buf, reinterpret_cast<RelocLevel0 *>(buf));
    return 1;
}

void PageDirectory::release() {
    if (buffer) {
        pdistd::free(buffer);
        buffer = 0;
        path[0] = 0;
    }
}

void PageDirectory::reset() {
    current = 0;
    state = 0;
    currentName[0] = 0;
    nextOverride[0] = 0;
}

void PageDirectory::clearSelection() {
    reset();
}

int PageDirectory::select(const char *name) {
    nextOverride[0] = 0;
    PageEntry *entry = find(name);
    if (entry) {
        current = entry;
        updatePath();
        return 1;
    }
    current = 0;
    return 0;
}

PageEntry *PageDirectory::find(const char *name) const {
    DirectoryFile *file = static_cast<DirectoryFile *>(buffer);
    PageEntry **match = findNamed(file->entries, file->count, name);
    if (!match)
        return 0;
    return *match;
}

int PageDirectory::hasNext() const {
    if (current && (current->next[0] || nextOverride[0]))
        return 1;
    return 0;
}

const char *PageDirectory::nextName() const {
    if (!nextOverride[0])
        return current->next;
    return nextOverride;
}

// The page imported next, in place of the one the directory names. An unknown name clears it.
void PageDirectory::setNextOverride(const char *name) {
    if (name) {
        if (find(name))
            strcpy(nextOverride, name);
        else
            nextOverride[0] = 0;
    } else {
        nextOverride[0] = 0;
    }
}

// Whether the page's buttons stand side by side.
int PageDirectory::isHorizontal() const {
    return current->flags & 1;
}

// Whether the selection runs on from the last button to the first.
int PageDirectory::wrapsSelection() const {
    return (current->flags >> 1) & 1;
}

void PageDirectory::updatePath() {
    if (current) {
        int i = 0;
        for (; i < reinterpret_cast<const PageDirNode *>(current)->childCount; i++) {
            const char *name = reinterpret_cast<const PageDirNode *>(current)->children[i]->name;
            for (int j = i + 1; j < reinterpret_cast<const PageDirNode *>(current)->childCount; j++) {
                if (garageNamesMatch__FPCcT0(name, reinterpret_cast<const PageDirNode *>(current)->children[j]->name)) {
                    state = 1;
                    return;
                }
            }
        }
    }
    state = 0;
}

int PageDirectory::findIndex(const char *name) const {
    if (current) {
        if (name) {
            for (int i = 0; i < reinterpret_cast<const PageDirNode *>(current)->childCount; i++) {
                if (garageNamesMatch__FPCcT0(reinterpret_cast<const PageDirNode *>(current)->children[i]->name, name)) {
                    return i;
                }
            }
        }
    }
    return 0;
}

const char *PageDirectory::formatPath(int index) {
    const char *code = languageInfo.getCode();
    int i = 0;
    int j = 0;
    while (path[i] != '\0') {
        char c = path[i];
        currentName[j] = c;
        j++;
        i++;
        if (c == '/') {
            strcpy(&currentName[j], code);
            j += strlen(code);
            currentName[j] = c;
            j++;
        }
    }
    currentName[j] = '\0';
    for (j = strlen(currentName) - 1; j >= 0 && currentName[j] != '.'; j--) {
    }
    pdistd::sprintf(&currentName[j], "%d.pmb", index);
    return currentName;
}

const char *PageDirectory::formatFirstPath() {
    return formatPath(1);
}

const char *PageDirectory::formatCurrentPath() {
    if (!current) {
        return 0;
    }
    return formatPath(current->type);
}

const char *PageDirectory::formatNextPath() {
    if (!current) {
        return 0;
    }
    const char *name = nextName();
    PageEntry *entry = find(name);
    if (!entry) {
        setDebugText(
            "\xa5\xa4\xa5\xf3\xa5\xdd\xa1\xbc\xa5\xc8\xa5\xda\xa1\xbc\xa5\xb8"
            "\xa4\xce\xb5\xad\xbd\xd2\xa4\xac\xb4\xd6\xb0\xe3\xa4\xc3\xa4\xc6"
            "\xa4\xa4\xa4\xde\xa4\xb9\n[%s]:%s:%d",
            name, "../../link_manager.cxx", 337);
        return 0;
    }
    return formatPath(entry->type);
}

int PageDirectory::isTypeOne() const {
    return current->type == 1;
}

int PageDirectory::isNextTypeOne() const {
    if (!hasNext()) {
        return 0;
    }
    PageEntry *entry = find(nextName());
    if (!entry) {
        return 0;
    }
    return entry->type == 1;
}

PageTreeNode *findTreeNode(PageTreeNode **nodes, int count, const char *name) {
    for (int i = 0; i < count; ++i) {
        if (strcmp(name, reinterpret_cast<const char *>(nodes[i])) == 0) {
            return nodes[i];
        }
        PageTreeNode *found = findTreeNode(nodes[i]->children, nodes[i]->childCount, name);
        if (found) {
            return found;
        }
    }
    return 0;
}

PageTreeNode *findInDir(const PageDirectory *dir, const char *name) {
    const PageTreeRoot *root = *reinterpret_cast<const PageTreeRoot * const *>(reinterpret_cast<const unsigned char *>(dir) + 4);
    if (!root) {
        return 0;
    }
    return findTreeNode(root->children, root->childCount, name);
}

} // namespace gt2k_menu
