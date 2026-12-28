#pragma implementation "page_command.h"
#include <string.h>
#include "core/menu/operator_base.h"
#include "core/menu/operator_list.h"
#include "core/menu/button_list_types.h"
#include "core/menu/car_goods_button_list.h"
#include "core/menu/smart_index_double_range.h"
#include "core/garage/named_value.h"
#include "core/graphics/pgl.h"
#include "core/menu/find_named.h"
#include "core/menu/menu_bgm_state.h"
#include "core/menu/menu_command.h"
#include "core/menu/menu_lock.h"
#include "core/menu/object.h"
#include "core/menu/page_action.h"
#include "core/menu/page_callback.h"
#include "core/menu/page_command.h"
#include "core/menu/page_directory.h"
#include "core/menu/page_manager.h"
#include "core/menu/page_manager_dispatch.h"
#include "core/menu/page_resources.h"
#include "core/menu/page_resources_builder.h"
#include "core/menu/records_navigation.h"
#include "core/menu/string_ring.h"
#include "core/system/audio_rpc.h"
#include "core/system/video_mode.h"
#include "core/system/virtual_slot.h"
#include "core/system/rtti_runtime.h"

extern void clearTextBuffer(void *buffer, int size);
extern void playMenuSe(int soundId);
int lookupNamedValue(NamedValue *entry, const char *key);
int handlePageButton(void *page, int button, int control, void *data);
int forwardPageButton(void *page, int button, int control, int event, void *data);

extern "C" {
void clearSliderWidgetField92__FUi(unsigned int res);
void setItemsHidden__Q29gt2k_menu10ButtonListi(void *list, int hidden);
void bindButtonList(void *list, void *owner, void *cb) __asm__("bind__Q29gt2k_menu10ButtonListPvT1");
const gt2k_menu::PageCommand *selectedButtonListPage(void *list)
    __asm__("selectedPage__Q29gt2k_menu10ButtonList");
void selectListIndex(gt2k_menu::ButtonList *list, int index)
    __asm__("selectIndexAndRefresh__Q29gt2k_menu10ButtonListi");
int startTransitiveScript(gt2k_menu::Transitive *obj, const void *script);
}

struct TextPageState {
    unsigned char reserved[2880];
    void *text;

    void setTextBuffer(void *buffer);
};

struct PageListStack {
    unsigned char managerPrefix[0xae4];
    int depth;
    gt2k_menu::Object *roots[2];
    gt2k_menu::ButtonList *lists[1];
};

namespace gt2k_menu {

extern int g_menuRenderBlocked;
extern int g_loggerRenderFlagA;
extern int g_loggerRenderFlagB;

struct ButtonEnableTestTable;
void setButtonListEnableTests(ButtonList *list, const ButtonEnableTestTable *table, void *ctx);
void setDebugText(const char *fmt, ...);
void setupPageAlphaTest();

struct PageBindingEntry {
    const char *name;
    int (*select)(void *, RecordsNavigation *);
};

struct PageFactory {
    const char *name;
    void *create;
    void *arg;
};

struct PageNodeHeader {
    unsigned char entryHeader[0xc4];
    char eventName[64];
    int childCount;
};

struct RouterInput {
    unsigned char state[260];
    int stickLimit;
};

struct PageInput {
    unsigned char state[200];
    int accept, cancel, left, right;
    int shoulder[4];
    int start, back;
    unsigned char repeat[16];
    int button;
};

struct NavigationEntry : PageEntry {
    char backPage[64];
    int allowsBack() const { return (flags >> 8) & 1; }
};

struct PageControlState {
    int done;
    int result;
    PageDirectory dir;
    PageResources commonResources;
    PageResources localResources;
    PageResources *activeResources;
    PageResources *importedResources;
    unsigned char historyAndInput[0xa18 - 0x1e4];
    int horizontal;
    int wrap;
    char pageName[0x40];
    char returnName[0x40];
    char path[0x40];
    RootObject *root;
    int depth;
    Object *roots[2];
    Object *pages[2];
    unsigned char musicState[0xb00 - 0xaf8];
    int handlerWords[15];
    int savedSelections;
    int currentCommand;
};

struct PageManagerOwner {
    unsigned char objectHeader[0x20];
    int paused;
};

struct RecordsOwner {
    unsigned char objectHeader[0x20];
    void *page;
};

struct PageTarget {
    unsigned char header[0x1c];
    const VirtualSlot *vtable;
    void triggerFirst() {
        const VirtualSlot &slot = vtable[16];
        reinterpret_cast<void (*)(void *)>(slot.function)(
            reinterpret_cast<char *>(this) + slot.adjust);
    }
    void triggerSecond() {
        const VirtualSlot &slot = vtable[17];
        reinterpret_cast<void (*)(void *)>(slot.function)(
            reinterpret_cast<char *>(this) + slot.adjust);
    }
    void triggerThird() {
        const VirtualSlot &slot = vtable[18];
        reinterpret_cast<void (*)(void *)>(slot.function)(
            reinterpret_cast<char *>(this) + slot.adjust);
    }
};

struct PageButtonOps {
    unsigned char header[0x1c];
    const VirtualSlot *vtable;
    unsigned char listState[276 - 0x20];
    float fade;
    PageTarget *selected() {
        const VirtualSlot &slot = vtable[9];
        return reinterpret_cast<PageTarget *(*)(void *)>(slot.function)(
            reinterpret_cast<char *>(this) + slot.adjust);
    }
    int close() {
        const VirtualSlot &slot = vtable[11];
        return reinterpret_cast<int (*)(void *)>(slot.function)(
            reinterpret_cast<char *>(this) + slot.adjust);
    }
};

struct PageCommandRouter {
    int status, result;
    PageDirectory directory;
    PageResources resources[2];
    PageResources *active;
    PageResources *secondary;
    unsigned char history[0xa14 - 0x1e4];
    RouterInput *input;
    int arguments[2];
    char pageName[64], nextName[64], path[64];
    Object *owner;
    int depth;
    Object *roots[2], *pages[2];
    int lastMusic;
    int keepMusic;
    PageHandlers<PageBinding> bindings;
    PageHandlers<PageCallback> callbacks;
    PageHandlers<PageEvent> events;
    PageHandlers<PageAction> actions;
    PageHandlers<PageFactory> factories;
    void *savedPages;
    int selection, suspended, lockBack, suppressTrigger;
    Object *overlay;
    int savedResult;

    PageEntry *findPage(const char *name) const;
    int dispatchAction(PageCommand *command, int *matched);
    void dispatchEvent(PageCommand *command, int value);
    void dispatchCurrentEvent();
    void *invokeCallback(int param);
    ButtonList *createPageList(ButtonListOwner *page, int start);
};

static const MenuCommand pageFadeInScript[] __asm__("_9gt2k_menu$pageFadeInScript") = {
    { MenuCommand::SetColor, { 0 }, 0, 0, { 0.0f, 0.0f, 0.0f, 1.0f }, 0 },
    { MenuCommand::FadeColor, { 0 }, 0, 0, { 0.0f, 0.0f, 0.0f, -2.0f, 0.5f }, 1 },
    { MenuCommand::Kill, { 0 }, 0, 0, { 0.0f }, 1 },
};

static const MenuCommand g_pageFadeParam[] __asm__("_9gt2k_menu$g_pageFadeParam") = {
    { MenuCommand::SetColor, { 0 }, 0, 0, { 0.0f }, 0 },
    { MenuCommand::FadeColor, { 0 }, 0, 0, { 0.0f, 0.0f, 0.0f, 4.0f, 0.25f }, 1 },
    { MenuCommand::Callback, { reinterpret_cast<int>(lockMenuInput) }, 0, 0, { 0.0f }, 0 },
    { MenuCommand::Wait, { 0 }, 0, 0, { 0.1f }, 1 },
    { MenuCommand::Kill, { 0 }, 0, 0, { 0.0f }, 1 },
};

static inline void playBackSound(RecordsNavigation *nav, int sound) {
    PageInput *pad = reinterpret_cast<PageInput *>(nav->input);
    if (pad->button == 64) {
        if (!nav->backRequested)
            nav->triggerCurrent();
    } else {
        playMenuSe(sound);
    }
}

static inline void activateButtonList(ButtonList *list) {
    const VirtualSlot *vtable = *reinterpret_cast<const VirtualSlot *const *>(
        reinterpret_cast<const char *>(list) + 0x1c);
    const VirtualSlot &slot = vtable[10];
    reinterpret_cast<void (*)(void *)>(slot.function)(
        reinterpret_cast<char *>(list) + slot.adjust);
}

PageManager::PageManager(void *control)
    : done(0),
      result(0),
      directory(),
      common(control),
      local(control),
      activeResources(0),
      importedResources(0),
      history(),
      input(static_cast<Control *>(control)),
      horizontal(0),
      wrap(0),
      owner(0),
      depth(0),
      music() {
    keepMusic = 0;
    bindings.entries = 0; bindings.count = 0; bindings.context = 0;
    callbacks.entries = 0; callbacks.count = 0; callbacks.context = 0;
    events.entries = 0; events.count = 0; events.context = 0;
    actions.entries = 0; actions.count = 0; actions.context = 0;
    factories.entries = 0; factories.count = 0; factories.context = 0;
    savedSelections = 0;
    currentCommand = 0;
    suspended = 0;
    backLocked = 0;
    backRequested = 0;
    overlay = 0;
}

void PageManager::reset(void *ownerObj, int param) {
    done = 0;
    result = 0;
    directory.reset();
    local.reset();
    common.reset();
    activeResources = 0;
    importedResources = 0;
    horizontal = 0;
    wrap = 0;
    name[0] = 0;
    returnName[0] = 0;
    path[0] = 0;
    owner = static_cast<Object *>(ownerObj);
    depth = 0;
    keepMusic = 0;
    bindings.entries = 0; bindings.count = 0; bindings.context = 0;
    callbacks.entries = 0; callbacks.count = 0; callbacks.context = 0;
    events.entries = 0; events.count = 0; events.context = 0;
    actions.entries = 0; actions.count = 0; actions.context = 0;
    factories.entries = 0; factories.count = 0; factories.context = 0;
    currentCommand = 0;
    for (int i = 0; i < 2; ++i) {
        roots[i] = 0;
        pages[i] = 0;
    }
    savedSelections = reinterpret_cast<NamedValue *>(param);
    suspended = 0;
    backRequested = 0;
    overlay = 0;
}

} // namespace gt2k_menu

extern "C" void updateControl(void *ptr) {
    gt2k_menu::PageControlState *state = static_cast<gt2k_menu::PageControlState *>(ptr);
    for (int i = 0; i < 2; i++) {
        if (state->roots[i]) {
            state->roots[i]->markDead();
            state->roots[i] = 0;
        }
        if (state->pages[i]) {
            state->pages[i]->markDead();
            state->pages[i] = 0;
        }
    }
    state->root->clear();
    state->currentCommand = 0;
    state->activeResources = 0;
    state->importedResources = 0;
    state->horizontal = 0;
    state->wrap = 0;
    state->pageName[0] = 0;
    state->returnName[0] = 0;
    state->path[0] = 0;
    state->handlerWords[0] = 0;
    state->handlerWords[1] = 0;
    state->handlerWords[2] = 0;
    state->handlerWords[3] = 0;
    state->handlerWords[4] = 0;
    state->handlerWords[5] = 0;
    state->handlerWords[6] = 0;
    state->handlerWords[7] = 0;
    state->handlerWords[8] = 0;
    state->handlerWords[9] = 0;
    state->handlerWords[10] = 0;
    state->handlerWords[11] = 0;
    state->handlerWords[12] = 0;
    state->handlerWords[13] = 0;
    state->handlerWords[14] = 0;
    state->done = 0;
    state->depth = 0;
    state->commonResources.resetArgs();
    state->localResources.resetArgs();
    state->dir.clearSelection();
    *reinterpret_cast<int *>(reinterpret_cast<unsigned char *>(state->root) + 0x20) = 0;
}

namespace gt2k_menu {

int loadControlPage(void *ptr, const void *file) {
    PageControlState *state = static_cast<PageControlState *>(ptr);
    if (!state->dir.load(static_cast<const char *>(file))) {
        setDebugText("no such file [%s]", file);
    }
    strcpy(state->path, state->dir.formatFirstPath());
    if (!state->commonResources.load(state->path)) {
        setDebugText("no such file [%s]", state->path);
    }
    return 1;
}

void unloadControlPage(void *ptr) {
    PageControlState *state = static_cast<PageControlState *>(ptr);
    state->localResources.release();
    state->commonResources.release();
    state->dir.release();
}

} // namespace gt2k_menu

void TextPageState::setTextBuffer(void *buffer) {
    if (buffer) clearTextBuffer(buffer, 332);
    text = buffer;
}

namespace gt2k_menu {

void PageManagerOps::pause() {
    reinterpret_cast<PageManagerOwner *>(owner)->paused = 1;
    setPageMode(4);
    g_menuRenderBlocked = 1;
}

void PageManagerOps::resume() {
    reinterpret_cast<PageManagerOwner *>(owner)->paused = 0;
    setPageMode(1);
    g_menuRenderBlocked = 0;
}

int RecordsNavigation::open(const char *pageName, int overrideName) {
    activeResources = 0;
    importedResources = 0;
    strcpy(name, pageName);
    if (!directory.select(pageName)) {
        setDebugText("cannot set page [%s]", pageName);
        return 0;
    }
    if (overrideName)
        directory.setNextOverride((const char *)overrideName);
    if (directory.isTypeOne()) {
        activeResources = &common;
    } else {
        activeResources = &local;
        const char *filePath = directory.formatCurrentPath();
        if (!local.loadIfChanged(filePath))
            setDebugText("cannot load [%s]", filePath);
    }
    horizontal = directory.isHorizontal();
    wrap = directory.wrapsSelection();
    if (!depth && directory.hasNext()) {
        if (directory.isNextTypeOne()) {
            if (activeResources == &common)
                setDebugText(
                    "\xa5\xa4\xa5\xf3\xa5\xdd\xa1\xbc\xa5\xc8\xa4\xb9\xa4\xeb\xa5\xda"
                    "\xa1\xbc\xa5\xb8\xa4\xcf\n\xa5\xd9\xa1\xbc\xa5\xb9\xa4\xce\xa5"
                    "\xda\xa1\xbc\xa5\xb8\xa4\xc8\xb0\xdb\xa4\xca\xa4\xeb\xc2\xb0\xc0"
                    "\xad(common or not)\xa4\xc7\xa4\xa2\xa4\xeb\xa4\xb3\xa4\xc8\xa1\xa3\n%s:%s:%d",
                    directory.nextName(), "../../page_manager.cxx", 338);
            else
                importedResources = &common;
        } else {
            if (activeResources == &local)
                setDebugText(
                    "\xa5\xa4\xa5\xf3\xa5\xdd\xa1\xbc\xa5\xc8\xa4\xb9\xa4\xeb\xa5\xda"
                    "\xa1\xbc\xa5\xb8\xa4\xcf\n\xa5\xd9\xa1\xbc\xa5\xb9\xa4\xce\xa5"
                    "\xda\xa1\xbc\xa5\xb8\xa4\xc8\xb0\xdb\xa4\xca\xa4\xeb\xc2\xb0\xc0"
                    "\xad(common or not)\xa4\xc7\xa4\xa2\xa4\xeb\xa4\xb3\xa4\xc8\xa1\xa3\n%s:%s:%d",
                    directory.nextName(), "../../page_manager.cxx", 350);
            else
                importedResources = &local;
        }
        const char *filePath = directory.formatNextPath();
        if (!importedResources->loadIfChanged(filePath))
            setDebugText("cannot load [%s]", filePath);
        if (!importedResources->selectPage(directory.nextName(), depth))
            setDebugText("no such import page [%s]", directory.nextName());
    }
    if (!activeResources->selectPage(pageName, depth))
        setDebugText("no such page [%s]", pageName);
    return 1;
}

void PageManagerDispatch::getCurrentPageName(char *out) {
    const char *first = reinterpret_cast<const StringRing *>(ring)->first();
    if (!first) {
        strcpy(out, defaultName);
    } else {
        strcpy(out, first);
    }
}

void PageManagerOps::triggerCurrent() {
    PageEntry *n = directory.current;
    if (!n) {
        return;
    }
    PageButtonOps *btn = reinterpret_cast<PageButtonOps *>(pages[depth]);
    if (!btn) {
        return;
    }
    PageTarget *target = btn->selected();
    if (!target)
        return;
    while (btn->fade > 1.0f)
        setPageMode(1);
    switch (n->flags & 0xc0) {
    case 0:
        playMenuSe(7);
        break;
    case 0x40:
        playMenuSe(5);
        target->triggerFirst();
        break;
    case 0x80:
        playMenuSe(5);
        target->triggerSecond();
        break;
    case 0xc0:
        playMenuSe(5);
        target->triggerThird();
        break;
    }
}

} // namespace gt2k_menu

int forwardPageButton(void *page, int button, int control, int event, void *data) {
    return handlePageButton(page, button, control, data);
}

namespace gt2k_menu {

void RecordsNavigation::push(int arg) {
    if (depth > 0) {
        close();
        return;
    }
    history.push(name);
    int d = depth;
    activeResources->pushedCommand = arg;
    int *entry = reinterpret_cast<int *>(pages[d]);
    if (entry != 0) {
        entry[0xec / 4] = 0;
    }
    depth = d + 1;
}

} // namespace gt2k_menu

int handlePageButton(void *page, int button, int control, void *data) {
    using namespace gt2k_menu;
    RecordsNavigation *nav = static_cast<RecordsNavigation *>(page);
    PageCommandRouter *router = static_cast<PageCommandRouter *>(page);
    PageManagerOps *ops = static_cast<PageManagerOps *>(page);
    PageCommand *command = reinterpret_cast<PageCommand *>(button);
    if (!nav->depth) {
        int matched = 0;
        const char *target = (const char *)router->dispatchAction(command, &matched);
        if (target) {
            if (matched)
                router->dispatchEvent(command, control);
            nav->history.push(nav->name);
            int depth = nav->depth;
            nav->activeResources->pushedCommand = button;
            if (nav->pages[depth])
                reinterpret_cast<int *>(nav->pages[depth])[0xec / 4] = 0;
            nav->depth = depth + 1;
            nav->open(target, 0);
            nav->enter(0);
            return 1;
        }
    }
    if (nav->savedSelections && nav->directory.state)
        nav->savedSelections->set(nav->name, control);
    router->dispatchEvent(command, control);
    switch (command->flags & 15) {
    case 0:
        if (!command->actionName[0])
            return 0;
        if (data)
            ops->triggerCurrent();
        static_cast<PageManagerDispatch *>(page)->getCurrentPageName(nav->returnName);
        ops->popAllPages();
        nav->activeResources->selection = command;
        nav->open(command->actionName, 0);
        nav->enter((int)nav->returnName);
        break;
    case 1:
        if (!command->actionName[0])
            return 0;
        if (data)
            ops->triggerCurrent();
        nav->push(button);
        nav->open(command->actionName, 0);
        nav->enter(0);
        break;
    case 2:
        if (data)
            ops->triggerCurrent();
        nav->done = 1;
        nav->result = 1;
        break;
    case 3:
        nav->goBack();
        break;
    case 4:
        break;
    }
    return 1;
}

namespace gt2k_menu {

int PageCommandRouter::dispatchAction(PageCommand *command, int *matched) {
    if (!actions.entries)
        return 0;
    if (command->actionName[0]) {
        PageAction *action = findNamed(actions.entries, actions.count, command->actionName);
        if (action) {
            *matched = 1;
            return action->invoke(actions.context, command);
        }
    }
    if (command->eventName[0]) {
        PageAction *action = findNamed(actions.entries, actions.count, command->eventName);
        if (action)
            return action->invoke(actions.context, command);
    }
    return 0;
}

void RecordsNavigation::restorePage() {
    const char *prev = history.last();
    history.pop();
    if (prev) {
        activeResources->pushedCommand = 0;
        close();
        --depth;
        reinterpret_cast<RecordsOwner *>(owner)->page = 0;
        int *entry = reinterpret_cast<int *>(pages[depth]);
        if (entry)
            entry[0xec / 4] = 1;
        open(prev, 0);
    }
}

void PageCommandRouter::dispatchEvent(PageCommand *command, int value) {
    if (events.entries && command->eventName[0]) {
        PageEvent *event = findNamed(events.entries, events.count, command->eventName);
        if (event)
            event->invoke(events.context, command, value, active);
    }
}

void PageCommandRouter::dispatchCurrentEvent() {
    const PageNodeHeader *node = *reinterpret_cast<const PageNodeHeader *const *>(
        reinterpret_cast<const unsigned char *>(&directory) + 4);
    if (node->eventName[0]) {
        PageEvent *event = findNamed(events.entries, events.count, node->eventName);
        if (event)
            event->invoke(events.context, 0, 0, active);
    }
}

int RecordsNavigation::goBack() {
    if (depth > 0) {
        playBackSound(this, 9);
        restorePage();
    } else {
        const char *back = static_cast<NavigationEntry *>(directory.current)->backPage;
        if (garageNamesMatch(back, "return"))
            back = returnName;
        if (*back) {
            playBackSound(this, 1);
            char previous[64];
            strcpy(previous, name);
            close();
            reinterpret_cast<PageCommandRouter *>(this)->dispatchCurrentEvent();
            open(back, 0);
            enter((int)previous);
        } else {
            playBackSound(this, 9);
            reinterpret_cast<PageCommandRouter *>(this)->dispatchCurrentEvent();
            finish();
            result = 0;
        }
    }
    return 1;
}

void finishLoggerOverlay(Object *, PageCommandRouter *router) {
    router->overlay = 0;
    g_loggerRenderFlagA = 1;
    g_loggerRenderFlagB = 0;
}

ButtonList *PageCommandRouter::createPageList(ButtonListOwner *page, int start) {
    ButtonList *list = static_cast<ButtonList *>(invokeCallback(start));
    if (!list) {
        const ButtonListLayout *layout = reinterpret_cast<const ButtonListLayout *>(active->groupItem("menu", 0));
        int scrollable = 1;
        float h, w, x, y;
        if (layout) {
            x = layout->x;
            y = layout->y;
            w = layout->w;
            h = layout->h;
            x = x + w * 0.5f;
            y = 448.0f - (y + h * 0.5f);
        } else {
            x = y = 0.0f;
            w = h = 0.0f;
            scrollable = 0;
        }
        if (page->m_count > 0) {
            list = new ButtonList(arguments[0], arguments[1], (int)active, x, y, w, h,
                                  page->m_names, page->m_count, 4.0f, scrollable, start, 0);
        }
    }
    return list;
}

int RecordsNavigation::enter(int previous) {
    resume();
    done = 0;
    if (!activeResources)
        return 0;
    PageEntry *entry = directory.currentEntry();
    if (!entry) {
        setDebugText("no page error");
        return 0;
    }
    switch (entry->flags & 0x30) {
    case 0x20:
        g_loggerRenderFlagA = 0;
        g_loggerRenderFlagB = 0;
        if (overlay)
            overlay->markDead();
        overlay = new Timer(reinterpret_cast<void (*)(void *)>(finishLoggerOverlay), this, VideoFrameRate / 2);
        overlay->attachTo(owner);
        break;
    case 0x10:
        g_loggerRenderFlagA = 1;
        g_loggerRenderFlagB = 0;
        break;
    case 0:
        g_loggerRenderFlagA = 0;
        g_loggerRenderFlagB = 0;
        break;
    }
    if (entry->flags & 4)
        fadeIn();
    roots[depth] = new Transitive;
    pages[depth] = 0;
    int start = -1;
    if (factories.entries) {
        PageBindingEntry *binding = findNamed(
            reinterpret_cast<PageBindingEntry *>(factories.entries), factories.count, name);
        if (binding)
            start = binding->select(factories.context, this);
    }
    if (start < 0)
        start = directory.findIndex(reinterpret_cast<const char *>(previous));
    if (start < 0 && savedSelections)
        start = lookupNamedValue(savedSelections, name);
    pages[depth] = reinterpret_cast<Object *>(createPageList(entry, start >= 0 ? start : 0));
    if (pages[depth]) {
        bindButtonList(pages[depth], this, reinterpret_cast<void *>(reinterpret_cast<unsigned int>(forwardPageButton)));
        if (bindings.entries) {
            PageFactory *table = findNamed(
                reinterpret_cast<PageFactory *>(bindings.entries), bindings.count, name);
            if (table)
                setButtonListEnableTests(
                    reinterpret_cast<ButtonList *>(pages[depth]),
                    reinterpret_cast<ButtonEnableTestTable *>(table), bindings.context);
        }
        activateButtonList(reinterpret_cast<ButtonList *>(pages[depth]));
        reinterpret_cast<Object *>(pages[depth])->attachTo(roots[depth]);
        if (pages[depth])
            setItemsHidden__Q29gt2k_menu10ButtonListi(pages[depth], suspended);
    }
    reinterpret_cast<PageResourcesBuilder *>(activeResources)->populateGroup(roots[depth]);
    if (importedResources)
        reinterpret_cast<PageResourcesBuilder *>(importedResources)->populateGroup(roots[depth]);
    roots[depth]->attachTo(owner);
    if (!keepMusic && !depth)
        music.updatePageBgm(name);
    setPageMode(10);
    return 1;
}

void *PageCommandRouter::invokeCallback(int param) {
    if (callbacks.entries) {
        PageNodeHeader *node = *reinterpret_cast<PageNodeHeader *const *>(
            reinterpret_cast<const unsigned char *>(&directory) + 4);
        if (node->childCount <= 0)
            return 0;
        for (int i = 0; i < callbacks.count; ++i) {
            PageCallback *cb = &callbacks.entries[i];
            void *item = active->groupItem(cb->name, 0);
            if (item) {
                return cb->invoke(callbacks.context, node, item, roots[depth],
                                  arguments[0], arguments[1], active, param);
            }
        }
    }
    return 0;
}

void RecordsNavigation::close() {
    PageEntry *n = directory.current;
    if (n) {
        if (overlay) {
            overlay->markDead();
            overlay = 0;
        }
        unsigned short flags = n->flags;
        if ((flags & 0x30) == 0x20) {
            g_loggerRenderFlagA = 0;
            g_loggerRenderFlagB = 0;
        }
        if (flags & 0x8) {
            clearOverlayAndEffects();
        }
    }
    if (pages[depth]) {
        savedResult = reinterpret_cast<PageButtonOps *>(pages[depth])->close();
        pages[depth] = 0;
    }
    if (depth == 0)
        pause();
    clearSliderWidgetField92__FUi(reinterpret_cast<unsigned int>(activeResources));
    if (importedResources)
        clearSliderWidgetField92__FUi(reinterpret_cast<unsigned int>(importedResources));
    if (roots[depth]) {
        if (depth > 0) {
            roots[depth]->broadcastEvent(0);
        } else {
            roots[depth]->markDead();
        }
        roots[depth] = 0;
    }
    setPageMode(2);
}

void PageManagerOps::popAllPages() {
    PageEntry *n = directory.current;
    if (n) {
        if (overlay) {
            overlay->markDead();
            overlay = 0;
        }
        unsigned short flags = n->flags;
        if ((flags & 0x30) == 0x20) {
            g_loggerRenderFlagA = 0;
            g_loggerRenderFlagB = 0;
        }
        if (flags & 0x8) {
            clearOverlayAndEffects();
        }
    }
    pause();
    clearSliderWidgetField92__FUi(reinterpret_cast<unsigned int>(activeResources));
    if (importedResources) {
        clearSliderWidgetField92__FUi(reinterpret_cast<unsigned int>(importedResources));
    }
    if (pages[depth]) {
        typedef int (*CloseFn)(Object *);
        unsigned char *vtbl = *reinterpret_cast<unsigned char **>(reinterpret_cast<unsigned char *>(pages[depth]) + 0x1c);
        CloseFn fn = *reinterpret_cast<CloseFn *>(vtbl + 0x5c);
        savedResult = fn(reinterpret_cast<Object *>(reinterpret_cast<unsigned char *>(pages[depth]) + *reinterpret_cast<short *>(vtbl + 0x58)));
    }
    while (depth >= 0) {
        pages[depth] = 0;
        if (depth > 0) {
            history.pop();
        }
        if (roots[depth]) {
            if (depth > 0) {
                roots[depth]->broadcastEvent(0);
            } else {
                roots[depth]->markDead();
            }
            roots[depth] = 0;
        }
        pages[depth] = 0;
        depth--;
    }
    depth = 0;
    setPageMode(2);
}

void RecordsNavigation::finish() {
    popAllPages();
    done = 1;
    resume();
}

} // namespace gt2k_menu

void selectPageListIndex(PageListStack *stack, int index) {
    gt2k_menu::ButtonList *list = stack->lists[stack->depth];
    if (list)
        selectListIndex(list, index);
}

static inline gt2k_menu::PageCommandRouter *pageRouter(unsigned int page) {
    return reinterpret_cast<gt2k_menu::PageCommandRouter *>(page);
}

int pageRouterSavedResult(unsigned int page) {
    return pageRouter(page)->savedResult;
}

namespace gt2k_menu {

void setupPageAlphaTest() {
    pglEnable(6);
    pglAlphaFunc(68, 1.0f);
}

void PageManagerOps::spawnFadeOverlay(const void *param) {
    Rectangle *rect = new Rectangle;
    rect->m_posX.setPosition(320.0f);
    rect->m_posY.setPosition(224.0f);
    rect->m_scaleX = 640.0f;
    rect->m_scaleY = 448.0f;
    rect->setPriority(10000.0f);
    startTransitiveScript(rect, param);
    rect->m_setupDraw = setupPageAlphaTest;
    rect->attachTo(owner);
}

void PageManagerOps::fadeIn() {
    spawnFadeOverlay(pageFadeInScript);
}

void PageManagerOps::clearOverlayAndEffects() {
    initMenuInputLock();
    spawnFadeOverlay(g_pageFadeParam);
    while (tryUnlockMenuInput()) {
        setPageMode(1);
    }
}

extern "C" void resetReplayOwner(PageManagerOps *ops, int flag) {
    ops->suspended = flag;
    Object *page = ops->pages[ops->depth];
    if (page) {
        setItemsHidden__Q29gt2k_menu10ButtonListi(page, flag);
    }
}

int RecordsNavigation::update() {
    if (suspended)
        return 0;
    if (backRequested) {
        goBack();
        backRequested = 0;
        return 1;
    }
    if (!horizontal) {
        if (reinterpret_cast<PageInput *>(input)->accept)
            activeResources->transitionMode = 1;
        else
            activeResources->transitionMode = 2;
    } else {
        if (reinterpret_cast<PageInput *>(input)->left)
            activeResources->transitionMode = 3;
        else
            activeResources->transitionMode = 4;
    }
    if (pages[depth]) {
        ButtonList *layer = reinterpret_cast<ButtonList *>(pages[depth]);
        const VirtualSlot *vtable = *reinterpret_cast<const VirtualSlot *const *>(
            reinterpret_cast<const char *>(layer) + 0x1c);
        reinterpret_cast<void (*)(void *, PageInput *)>(vtable[13].function)(
            reinterpret_cast<char *>(layer) + vtable[13].adjust, reinterpret_cast<PageInput *>(input));
        if (currentCommand) {
            const PageCommand *command = selectedButtonListPage(pages[depth]);
            if (command)
                *currentCommand = *command;
        }
    }
    if (!backLocked && reinterpret_cast<PageInput *>(input)->back &&
        static_cast<NavigationEntry *>(directory.current)->allowsBack())
        goBack();
    int pressed = 0;
    if (reinterpret_cast<PageInput *>(input)->accept ||
        reinterpret_cast<PageInput *>(input)->cancel ||
        reinterpret_cast<PageInput *>(input)->left ||
        reinterpret_cast<PageInput *>(input)->right ||
        reinterpret_cast<PageInput *>(input)->start ||
        reinterpret_cast<PageInput *>(input)->back)
        pressed = 1;
    return pressed;
}

template PageBindingEntry *findNamed<PageBindingEntry>(PageBindingEntry *entries, int count, const char *name);
template PageFactory *findNamed<PageFactory>(PageFactory *entries, int count, const char *name);

} // namespace gt2k_menu

__asm__(".globl _9gt2k_menu$pageFadeInScript\n"
        ".globl _9gt2k_menu$g_pageFadeParam\n"
        ".globl _GLOBAL_$F$_9gt2k_menu$pageFadeInScript\n"
        "_GLOBAL_$F$_9gt2k_menu$pageFadeInScript = _GLOBAL_$F$__Q29gt2k_menu11PageManagerPv\n");

extern "C" {
void slot___tfQ29gt2k_menu11PageManager() __asm__("__tfQ29gt2k_menu11PageManager");
void slot_createPageList()
    __asm__("createPageList__Q29gt2k_menu17PageCommandRouterPQ29gt2k_menu15ButtonListOwneri");
}

extern const VirtualSlot pageManagerVtable[2] __asm__("_vt$Q29gt2k_menu11PageManager");
const VirtualSlot pageManagerVtable[2] __attribute__((aligned(8))) = {
    VIRTUAL_SLOT(__tfQ29gt2k_menu11PageManager),
    VIRTUAL_SLOT(createPageList),
};

#define PAGE_MANAGER_OWNER
#include "core/menu/page_command.h"
