#ifndef GT3_CORE_MENU_PAGE_MANAGER_H
#define GT3_CORE_MENU_PAGE_MANAGER_H

#include "core/menu/menu_bgm_state.h"
#include "core/menu/page_directory.h"
#include "core/menu/page_resources.h"
#include "core/menu/string_ring.h"

struct Control;
struct NamedValue;

extern "C" int setPageMode(int mode);

namespace gt2k_menu {

class ButtonList;
class Object;
class Timer;
struct PageBinding;
struct PageCallback;
struct PageAction;
struct PageFactory;
struct PageCommand;

struct PageEvent {
    typedef void (*Handler)(void *owner, PageCommand *command, int value, PageResources *resources);

    const char *name;
    Handler invoke;

    template<class Callback>
    PageEvent(const char *eventName, Callback callback)
        : name(eventName), invoke(reinterpret_cast<Handler>(callback)) {}
};

template<class T>
struct PageHandlers {
    T *entries;
    int count;
    void *context;
};

/* Runs the pages of one page directory: loads each page, builds its items and button list, and
   turns the buttons pressed on it into events, actions and further pages. */
class PageManager {
public:
    int done;
    int result;
    PageDirectory directory;
    PageResources common, local;
    PageResources *activeResources;
    PageResources *importedResources;
    StringRing history;
    Control *input;
    int horizontal;
    int wrap;
    char name[64];
    char returnName[64];
    char path[64];
    Object *owner;
    int depth;
    Object *roots[2];
    Object *pages[2];
    MenuBgmState music;
    int keepMusic;
    PageHandlers<PageBinding> bindings;
    PageHandlers<PageCallback> callbacks;
    PageHandlers<PageEvent> events;
    PageHandlers<PageAction> actions;
    PageHandlers<PageFactory> factories;
    NamedValue *savedSelections;
    PageCommand *currentCommand;
    int suspended;
    int backLocked;
    int backRequested;
    Timer *overlay;
    int savedResult;

    PageManager(void *owner);
    // Builds the button list of a page being entered, with the button at `start` selected.
    virtual ButtonList *createPageList(PageEntry *entry, int start)
        __asm__("createPageList__Q29gt2k_menu17PageCommandRouterPQ29gt2k_menu15ButtonListOwneri");
    void reset(void *owner, int param);
    void suspend();
    void setBindingsInline(PageBinding *data, int count, void *context) {
        bindings.entries = data;
        bindings.count = count;
        bindings.context = context;
    }
    void setCallbacksInline(PageCallback *data, int count, void *context) {
        callbacks.entries = data;
        callbacks.count = count;
        callbacks.context = context;
    }
    void setEventsInline(PageEvent *data, int count, void *context) {
        events.entries = data;
        events.count = count;
        events.context = context;
    }
    void setActionsInline(PageAction *data, int count, void *context) {
        actions.entries = data;
        actions.count = count;
        actions.context = context;
    }
    void setFactoriesInline(PageFactory *data, int count, void *context) {
        factories.entries = data;
        factories.count = count;
        factories.context = context;
    }
    void setRecordsInline(PageRecord *data, int count, int param) {
        common.setRecords(data, count, param);
        local.setRecords(data, count, param);
    }
    int isDone() const { return done; }
    int getResult() const { return result; }
    void setSuspended() { backRequested = 1; }
    void requestBack() { backRequested = 1; }
    PageResources *getResources() const { return activeResources; }
    Object *getRoot() const { return roots[depth]; }
    int currentIndex() const { return depth; }
    Object *currentPage() const;
    Object *currentRoot() const;
    PageDirectory *getDirectory();
    void setFactories(PageFactory *data, int count, void *context);
    void setActions(PageAction *data, int count, void *context);
    void setEvents(PageEvent *data, int count, void *context);
    void setCallbacks(PageCallback *data, int count, void *context);
    void setBindings(PageBinding *data, int count, void *context);
    void setLinks(PageLink *data, int count, int param);
    void setValues(PageValue *data, int count, int param);
    void setRecords(PageRecord *data, int count, int param);
};

} // namespace gt2k_menu
#endif
