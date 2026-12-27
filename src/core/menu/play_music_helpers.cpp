#define GT3_RAW_LIST_VTABLE_IMPL 1
#define GT3_PLAY_MUSIC_WIDGET_INTERFACE 1
#include "core/menu/interrupt_lock.h"
#include "core/menu/object.h"
#include "core/menu/raw_factory.h"
#include "music_logger_widgets.h"
#include "core/system/pdistd_print_format.h"
#include "core/system/video_mode.h"
#include "core/system/virtual_slot.h"
#include "core/menu/operator_base.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#include "core/menu/smart_index_double_range.h"
#include "core/menu/operator_list.h"
#include "core/menu/menu_vtable_slots.h"

extern void playMenuSe(int soundId);
extern void setPlaylistShuffle(unsigned int param_0, unsigned int param_1);
extern void setRawListFocusMode(unsigned int param_0, unsigned int param_1);
extern void updateListAnimation(unsigned int list, unsigned long a, unsigned long b);

namespace gameAudio {
void stopPlayback();
}

extern "C" {
void playMusicTrack(int group, int track, int mode, float gain);
void destroyPlayMusicBoxBase(void *, int) __asm__("_$_Q29gt2k_menu12PlayMusicBox");
void destroyRawListBase(void *, int) __asm__("_$_Q29gt2k_menu7RawList");
void destroyRawWindowBase(void *, int) __asm__("_$_Q29gt2k_menu9RawWindow");
void initRawClassRegistry(void *, const gt2k_menu::RawClassDesc *) __asm__("__Q29gt2k_menu16RawClassRegistryPCQ29gt2k_menu12RawClassDesc");
void moveListItem(void *, void *, void *);

void slot___tfQ29gt2k_menu12PlayMusicBox() __asm__("__tfQ29gt2k_menu12PlayMusicBox");
void slot__$_Q29gt2k_menu12PlayMusicBox() __asm__("_$_Q29gt2k_menu12PlayMusicBox");
void slot_getClassName__CQ29gt2k_menu12PlayMusicBox() __asm__("getClassName__CQ29gt2k_menu12PlayMusicBox");
void slot_onRawSlot10__Q29gt2k_menu12PlayMusicBox() __asm__("onRawSlot10__Q29gt2k_menu12PlayMusicBox");
void slot_onNotify__Q29gt2k_menu12PlayMusicBoxPQ29gt2k_menu9RawWindowii() __asm__("onNotify__Q29gt2k_menu12PlayMusicBoxPQ29gt2k_menu9RawWindowii");
void slot_notifyLoggerList__9gt2k_menuPQ29gt2k_menu9RawWindowT1ii() __asm__("notifyLoggerList__9gt2k_menuPQ29gt2k_menu9RawWindowT1ii");
void slot_onRawStateChange__Q29gt2k_menu12PlayMusicBox() __asm__("onRawStateChange__Q29gt2k_menu12PlayMusicBox");
void slot___tfQ29gt2k_menu15PlayMusicBoxPop() __asm__("__tfQ29gt2k_menu15PlayMusicBoxPop");
void slot_destroyPlayMusicBoxPop() __asm__("destroyPlayMusicBoxPop");
void slot_getClassName__CQ29gt2k_menu15PlayMusicBoxPop() __asm__("getClassName__CQ29gt2k_menu15PlayMusicBoxPop");
void slot_onRawSlot10__Q29gt2k_menu15PlayMusicBoxPop() __asm__("onRawSlot10__Q29gt2k_menu15PlayMusicBoxPop");
void slot_setTuningOwnerFlag__FUiUi() __asm__("setTuningOwnerFlag__FUiUi");
void slot___tfQ29gt2k_menu11PlayModeBox() __asm__("__tfQ29gt2k_menu11PlayModeBox");
void slot_destroyPlayModeBox() __asm__("destroyPlayModeBox");
void slot_getClassName__CQ29gt2k_menu11PlayModeBox() __asm__("getClassName__CQ29gt2k_menu11PlayModeBox");
void slot_onRawSlot10__Q29gt2k_menu11PlayModeBox() __asm__("onRawSlot10__Q29gt2k_menu11PlayModeBox");
void slot_updatePlayModeFocus() __asm__("updatePlayModeFocus");
void slot_syncSelection__Q29gt2k_menu13MusicListViewUi() __asm__("syncSelection__Q29gt2k_menu13MusicListViewUi");
void slot___tfQ29gt2k_menu8PlayList() __asm__("__tfQ29gt2k_menu8PlayList");
void slot_destroyPlayList() __asm__("destroyPlayList");
void slot_getClassName__CQ29gt2k_menu8PlayList() __asm__("getClassName__CQ29gt2k_menu8PlayList");
void slot_updateCursor__Q29gt2k_menu13MusicListViewUlUl() __asm__("updateCursor__Q29gt2k_menu13MusicListViewUlUl");
void slot_onNotify__Q29gt2k_menu14TrackSelectionPQ29gt2k_menu9RawWindowii() __asm__("onNotify__Q29gt2k_menu14TrackSelectionPQ29gt2k_menu9RawWindowii");
void slot_transferTrackSelection() __asm__("transferTrackSelection");
void slot___tfQ29gt2k_menu11PlayListBox() __asm__("__tfQ29gt2k_menu11PlayListBox");
void slot_destroyPlayListBox() __asm__("destroyPlayListBox");
void slot_getClassName__CQ29gt2k_menu11PlayListBox() __asm__("getClassName__CQ29gt2k_menu11PlayListBox");
void slot_setPlayListBoxActive() __asm__("setPlayListBoxActive");
}

struct RawListCountLayout {
    unsigned char base[600];
    int itemCount;
};

extern const VirtualSlot PlayListBoxDispatch[] __asm__("_vt$Q29gt2k_menu11PlayListBox");
extern const VirtualSlot PlayListDispatch[] __asm__("_vt$Q29gt2k_menu8PlayList");
extern const VirtualSlot PlayModeBoxDispatch[] __asm__("_vt$Q29gt2k_menu11PlayModeBox");
extern const VirtualSlot PlayMusicBoxPopDispatch[] __asm__("_vt$Q29gt2k_menu15PlayMusicBoxPop");
extern const VirtualSlot PlayMusicBoxDispatch[] __asm__("_vt$Q29gt2k_menu12PlayMusicBox");

static inline void resetObjectVptr(void *object, const VirtualSlot *vtable) {
    reinterpret_cast<const VirtualSlot **>(object)[7] = vtable;
}

#define DEFINE_WIDGET(Cls) \
    const char *Cls::getClassName() const { \
        return s_className; \
    } \
    Cls *Cls::create(int word0, int word1, int word2, int word3, int word4, int word5, int word6, int word7) { \
        RawWindowParam param; \
        param.words[0] = word0; \
        param.words[1] = word1; \
        param.words[2] = word2; \
        param.words[3] = word3; \
        param.words[4] = word4; \
        param.words[5] = word5; \
        param.words[6] = word6; \
        param.words[7] = word7; \
        return create(&param); \
    } \
    Cls *Cls::create(const RawWindowParam *param) { \
        if (!checkParam(param)) \
            return 0; \
        return new Cls(param); \
    } \
    bool Cls::checkParam(const RawWindowParam *) { \
        return true; \
    }

namespace gt2k_menu {

extern RawWindow *createChildWindow(RawWindow *, const char *, const char *, const RawWindowParam *, int, int, int, int);

struct PlaylistSettings {
    int count;
    unsigned short flags;
    signed char shuffle, playing;
    unsigned char reserved[8];
    MusicTrackId entries[64];
};

struct MusicBoxOwner {
    unsigned char data[4224];
    PlaylistSettings playlist;
};

struct ModeButtonLayout {
    unsigned char pad0[352];
    const char *m_focusImage;
    unsigned char pad1[496 - 356];
    int m_fixedPosition;
    unsigned char pad2[508 - 500];
    const char *m_selectedImage;
    void configure(const char **name) {
        m_selectedImage = name[1];
        m_fixedPosition = 1;
        m_focusImage = name[1];
    }
};

struct PopupParam : RawWindowParam {
    PopupParam(const RawWindowParam *param, const char *check, const char *label) {
        words[0] = param->words[0];
        words[1] = param->words[1];
        words[2] = param->words[2];
        words[3] = param->words[3];
        words[4] = reinterpret_cast<int>(check);
        words[5] = reinterpret_cast<int>(label);
        words[6] = 0;
        words[7] = 0;
    }
    const RawWindowParam *get() const { return this; }
};

struct MusicListView {
    unsigned char pad0[532];
    int m_count;
    unsigned char pad1[sizeof(RawList) - 536];
    int reserved;
    Transitive *cursor;
    RawList *asRawList() { return reinterpret_cast<RawList *>(this); }
    void updateCursor(unsigned long a, unsigned long b);
    void syncSelection(unsigned int selection);
};

struct SelectedPlaylist {
    unsigned int count;
    unsigned short flags;
    signed char shuffle, playing;
    unsigned char reserved[8];
    MusicTrackId entries[64];
};

struct MusicLibrary {
    unsigned char playlists[4224];
    SelectedPlaylist selected;
};

struct TrackRowLayout {
    unsigned char base[sizeof(RawList)];
    char m_label[128];
    MusicTrackId m_track;
    const MusicTrackId &track() const { return m_track; }
};

struct TrackPlayer {
    unsigned char data[2888];
    int reordering;
};

struct TrackItemLayout {
    unsigned char base[sizeof(RawWindow)];
    RawList *m_parentItem;
    RawListItem *m_previous;
    RawListItem *m_next;
    RawListItem *previous() const { return m_previous; }
    RawListItem *next() const { return m_next; }
};

struct TrackSelection : RawList {
    explicit TrackSelection(const RawWindowParam *);
    virtual ~TrackSelection();
    MusicLibrary *library;
    RawWindow *popup;
    RawList *mode;
    TrackPlayer *player;
    virtual int onNotify(RawWindow *, int, int);

    void loadTracks();
    void saveTracks();
};

struct TrackListView {
    unsigned char data[544];
    PlayListBox *owner;
    int enabled;
};

const char *PlayMusicBox::s_className = "PlayMusicBox";
extern "C" {
    extern const RawClassDesc descMusicBox = {
        "PlayMusicBox", (RawWidgetCreateFn)(PlayMusicBox *(*)(const RawWindowParam *))&PlayMusicBox::create
    };
    int regMusicBox[sizeof(RawClassRegistry) / sizeof(int)] = { 0 };
}
DEFINE_WIDGET(PlayMusicBox)

PlayMusicBox::PlayMusicBox(const RawWindowParam *param) : RawList(param) {
    int owner = param->words[0];
    const char *checkName = reinterpret_cast<const char *>(param->words[4]);
    m_owner = reinterpret_cast<MusicBoxOwner *>(owner);
    int labelOverride = param->words[5];
    if (!checkName) checkName = "check_box";
    const char *labelName = reinterpret_cast<const char *>(labelOverride);
    if (!labelName) labelName = "label_box";
    int resource = param->words[1];
    RawWindowParam child;
    child.words[0] = owner;
    child.words[1] = resource;
    child.words[2] = param->words[2];
    child.words[3] = param->words[3];
    m_focusImage = "label_check_focus";
    child.words[6] = 0;
    child.words[7] = 0;
    child.words[4] = 0;
    child.words[5] = 0;
    setVertical(0, 1);
    m_fixedSize = 1;
    m_track = m_owner->playlist.entries[0];
    m_playCheck = static_cast<RawCheckBox *>(createChildWindow(this, "RawCheckBox", checkName, param, 0, 0, 0, 0));
    reinterpret_cast<int *>(m_playCheck)[124] = 1;
    append(m_playCheck, 1);
    RawListItem *label = static_cast<RawListItem *>(createChildWindow(this, "RawLabel", labelName, param, 0, 0, 0, 0));
    m_labelWindow = label;
    reinterpret_cast<int *>(label)[124] = 1;
    append(label, 1);
    m_blink = 0.0f;
}

PlayMusicBox::~PlayMusicBox() {}

int PlayMusicBox::onNotify(RawWindow *sender, int message, int arg) {
    if (isWithinClass("PlayMusicBoxPop")) {
        switch (message) {
        case 1:
            postNotify(9, 0);
            return 0;
        case 5:
        case 6:
            return 0;
        }
    }
    switch (message) {
    case 7:
        if (m_playCheck == sender) {
            int checked = static_cast<RawCheckBox *>(sender)->m_checked;
            playMenuSe(7);
            setPlaying(checked);
            updatePlayback(checked);
            return 0;
        }
        break;
    case 1:
        if (m_labelWindow == sender) {
            postNotify(8, 0);
            return 0;
        }
        break;
    }
    return RawList::onNotify(sender, message, arg);
}

void PlayMusicBox::onRawSlot10() {
    if (m_focus) {
        int i;
        m_blink -= 1.0f / VideoFrameRate;
        if (m_blink < 0.0f)
            m_blink = 0.5f;
        float scale = m_blink + 1.0f;
        setImage(m_focusImage, 0, 0);
        int enabled = disableInterrupts();
        for (i = 0; i < 4; ++i) {
            float *color = m_colors[i];
            float red = color[0];
            float green = color[1];
            float blue = color[2];
            color[0] = red * scale;
            color[1] = green * scale;
            color[2] = blue * scale;
        }
        if (enabled)
            EI();
        if (m_playCheck->hasFocus()) {
            m_playCheck->setImage(m_playCheck->focusImage(), 0, 0);
            int enabled = disableInterrupts();
            for (i = 0; i < 4; ++i) {
                float *color = m_playCheck->m_colors[i];
                float red = color[0];
                float green = color[1];
                float blue = color[2];
                color[0] = red * scale;
                color[1] = green * scale;
                color[2] = blue * scale;
            }
            if (enabled)
                EI();
        }
        if (m_labelWindow->hasFocus()) {
            m_labelWindow->setImage(m_labelWindow->focusImage(), 0, 0);
            int enabled = disableInterrupts();
            for (i = 0; i < 4; ++i) {
                float *color = m_labelWindow->m_colors[i];
                float red = color[0];
                float green = color[1];
                float blue = color[2];
                color[0] = red * scale;
                color[1] = green * scale;
                color[2] = blue * scale;
            }
            if (enabled)
                EI();
        }
    } else {
        m_blink = 0.0f;
    }
}

void PlayMusicBox::setPlaying(int playing) {
    m_track.playing = playing;
    updatePlayback(m_track.playing != 0);
}

void PlayMusicBox::updatePlayback(int enabled) {
    if (enabled) {
        int index;
        getMusicTrackInfo(&m_track, &index);
        playMusicTrack(20, index | 0x1000, 1, 1.0f);
    } else {
        gameAudio::stopPlayback();
    }
}

void PlayMusicBox::onRawStateChange(int focus) {
    RawList::onRawStateChange(focus);
    PlayList *list = static_cast<PlayList *>(dynamic_cast<RawWindow *>(m_parent));
    if (!list->m_popup->isHierarchyVisible())
        updatePlayback(m_track.playing != 0);
}

void PlayMusicBox::setTrack(const MusicTrackId *track) {
    m_track = *track;
    refreshChild(m_track.playing != 0);
    const gameAudio::MusicEntry *info = getMusicTrackInfo(&m_track, 0);
    pdistd::sprintf(m_label, "%s / %s", info->title, info->artist);
    setLabel(m_label);
}

void PlayMusicBox::refreshChild(int checked) {
    if (m_playCheck)
        m_playCheck->setChecked(checked);
}

void PlayMusicBox::setLabel(const char *text) {
    if (m_labelWindow) {
        m_labelWindow->setText(text);
    }
}

const char *PlayMusicBoxPop::s_className = "PlayMusicBoxPop";
extern "C" {
    extern const RawClassDesc descMusicBoxPop = {
        "PlayMusicBoxPop", (RawWidgetCreateFn)(PlayMusicBoxPop *(*)(const RawWindowParam *))&PlayMusicBoxPop::create
    };
    int regMusicBoxPop[sizeof(RawClassRegistry) / sizeof(int)] = { 0 };
}
DEFINE_WIDGET(PlayMusicBoxPop)

PlayMusicBoxPop::PlayMusicBoxPop(const RawWindowParam *param)
    : PlayMusicBox(PopupParam(param, "pop_check_box", "pop_label_box").get()) {
    m_ignoreParentClip = 1;
    selectAt(1);
    setEnabled(0);
}

void PlayMusicBoxPop::destroy(int flags) {
    resetObjectVptr(this, PlayMusicBoxPopDispatch);
    destroyPlayMusicBoxBase(this, 0);
    if (flags & 1)
        Object::operator delete(this);
}

void PlayMusicBoxPop::onRawStateChange(int focus) {
    m_focus = focus;
}

void PlayMusicBoxPop::onRawSlot10() {
    if (m_focus) {
        m_blink -= 1.0f / VideoFrameRate;
        if (m_blink < 0.0f)
            m_blink = 0.5f;
        float scale = 2.0f * m_blink + 0.5f;
        int enabled = disableInterrupts();
        float (*dst)[4] = m_colors;
        for (int corner = 3; corner != -1; --corner, ++dst) {
            const float *base = m_baseColors[3 - corner];
            (*dst)[0] = base[0];
            (*dst)[1] = base[1];
            (*dst)[2] = base[2];
            (*dst)[3] = base[3];
        }
        for (int i = 0; i < 4; ++i) {
            float *color = m_colors[i];
            float red = color[0];
            float green = color[1];
            float blue = color[2];
            color[0] = red * scale;
            color[1] = green * scale;
            color[2] = blue * scale;
        }
        if (enabled)
            EI();
    } else {
        m_blink = 0.0f;
    }
}

const char *PlayModeBox::s_className = "PlayModeBox";
extern "C" {
    extern const RawClassDesc descModeBox = {
        "PlayModeBox", (RawWidgetCreateFn)(PlayModeBox *(*)(const RawWindowParam *))&PlayModeBox::create
    };
    int regModeBox[sizeof(RawClassRegistry) / sizeof(int)] = { 0 };
}
DEFINE_WIDGET(PlayModeBox)

PlayModeBox::PlayModeBox(const RawWindowParam *param) : RawList(param) {
    m_focusImage = "label_check_focus";
    const char *names[] = { "button_straight", "button_straight_focus", "button_shuffle", "button_shuffle_focus", 0 };
    setVertical(0, 1);
    m_fixedSize = 1;
    for (const char **name = names; *name; name += 2) {
        RawListItem *button = static_cast<RawListItem *>(createChildWindow(this, "RawListItem", name[0], param, 0, 0, 0, 0));
        reinterpret_cast<ModeButtonLayout *>(button)->configure(name);
        append(button, 1);
    }
    blink = 0.0f;
}

void PlayModeBox::destroy(int flags) {
    resetObjectVptr(this, PlayModeBoxDispatch);
    destroyRawListBase(this, 0);
    if (flags & 1)
        Object::operator delete(this);
}

void PlayModeBox::onRawStateChange(int stop) {
    RawList::onRawStateChange(stop);
    if (stop)
        gameAudio::stopPlayback();
}

void MusicListView::syncSelection(unsigned int selection) {
    setRawListFocusMode(reinterpret_cast<unsigned int>(this), selection);
    int index = asRawList()->indexOf(0);
    for (int i = 0; i < m_count; ++i) {
        RawListItem *item = asRawList()->at(i);
        if (item) item->setSelected(i == index);
    }
}

void PlayModeBox::onRawSlot10() {
    if (m_focus) {
        blink -= 1.0f / VideoFrameRate;
        if (blink < 0.0f)
            blink = 0.5f;
        float scale = blink + 1.0f;
        setImage(m_focusImage, 0, 0);
        int enabled = disableInterrupts();
        for (int i = 0; i < 4; ++i) {
            float *color = m_colors[i];
            float red = color[0];
            float green = color[1];
            float blue = color[2];
            color[0] = red * scale;
            color[1] = green * scale;
            color[2] = blue * scale;
        }
        if (enabled)
            EI();
    } else {
        blink = 0.0f;
    }
}

const char *PlayList::s_className = "PlayList";
extern "C" {
    extern const RawClassDesc descPlayList = {
        "PlayList", (RawWidgetCreateFn)(PlayList *(*)(const RawWindowParam *))&PlayList::create
    };
    int regPlayList[sizeof(RawClassRegistry) / sizeof(int)] = { 0 };
}
DEFINE_WIDGET(PlayList)

PlayList::PlayList(const RawWindowParam *param) : RawList(param) {
    m_listReserved = param->words[0];
    m_player = reinterpret_cast<char *>(m_listReserved) + 740;
    m_popup = createChildWindow(this, "PlayMusicBoxPop", "pop_label_check_box", param, 0, 0, 0, 0);
    m_popup->setVisible(0);
    PlaylistSettings *list = &reinterpret_cast<MusicBoxOwner *>(m_listReserved)->playlist;
    m_trackCount = list->count;
    for (int i = 0; i < m_trackCount; ++i) {
        PlayMusicBox *row = static_cast<PlayMusicBox *>(createChildWindow(this, "PlayMusicBox", "label_check_box", param, 0, 0, 0, 0));
        row->setTrack(&list->entries[i]);
        append(row, 1);
    }
    m_mode = static_cast<RawList *>(createChildWindow(this, "PlayModeBox", "mode_select_box", param, 0, 0, 0, 0));
    append(m_mode, 1);
    m_mode->selectAt(list->shuffle != 0);
}

void PlayList::destroy(int flags) {
    resetObjectVptr(this, PlayListDispatch);
    destroyRawListBase(this, 0);
    if (flags & 1)
        Object::operator delete(this);
}

void MusicListView::updateCursor(unsigned long a, unsigned long b) {
    updateListAnimation(reinterpret_cast<unsigned int>(this), a, b);
    RawListItem *item = asRawList()->at(-1);
    if (item) cursor->m_posY.setPosition(item->m_posY.getPosition());
}

// While the popup is up, the selected track is held, and moving to the previous or next row moves it there.
int TrackSelection::onNotify(RawWindow *sender, int message, int arg) {
    if (sender == this) {
        switch (message) {
        case 2:
            if (!popup->isHierarchyVisible()) saveTracks();
            break;
        case 3:
            if (popup->isHierarchyVisible()) {
                RawListItem *item = reinterpret_cast<TrackItemLayout *>(m_selected)->previous();
                if (item) {
                    int index = indexOf(m_selected);
                    remove(item, 0);
                    insert(item, index, 1);
                    selectItem(item);
                }
            }
            break;
        case 4:
            if (popup->isHierarchyVisible()) {
                RawListItem *item = reinterpret_cast<TrackItemLayout *>(m_selected)->next();
                if (item) {
                    int index = indexOf(m_selected);
                    if (index + 2 >= m_count) {
                        playMenuSe(4);
                        return 0;
                    }
                    remove(item, 0);
                    insert(item, index, 1);
                    selectItem(item);
                }
            }
            break;
        }
    }
    switch (message) {
    case 8:
        static_cast<PlayMusicBox *>(popup)->setTrack(&reinterpret_cast<TrackRowLayout *>(sender)->track());
        popup->onRawSlot15(m_windowState);
        popup->setVisible(1);
        onRawSlot25(0);
        playMenuSe(7);
        player->reordering = 1;
        return 0;
    case 9:
        popup->onRawSlot15(0);
        popup->setVisible(0);
        onRawSlot25(1);
        playMenuSe(10);
        player->reordering = 0;
        return 0;
    }
    return RawList::onNotify(sender, message, arg);
}

extern "C" void transferTrackSelection(RawListCountLayout *listBox, void *first, void *second) {
    RawList *list = reinterpret_cast<RawList *>(listBox);
    if (list->indexOf(static_cast<RawListItem *>(first)) < listBox->itemCount &&
        list->indexOf(static_cast<RawListItem *>(second)) < listBox->itemCount)
        moveListItem(listBox, first, second);
}

// Shows the selected playlist, one row to a track.
void TrackSelection::loadTracks() {
    int enabled = disableInterrupts();
    SelectedPlaylist *list = &library->selected;
    for (unsigned int i = 0; i < list->count; ++i) {
        PlayMusicBox *row = static_cast<PlayMusicBox *>(at(i));
        row->setTrack(&list->entries[i]);
    }
    mode->selectAt(list->shuffle != 0);
    if (enabled) EI();
}

// Stores the rows in their present order as the selected playlist.
void TrackSelection::saveTracks() {
    int enabled = disableInterrupts();
    SelectedPlaylist *list = &library->selected;
    for (unsigned int i = 0; i < list->count; ++i) {
        TrackRowLayout *row = reinterpret_cast<TrackRowLayout *>(at(i));
        MusicTrackId *track = &list->entries[i];
        *track = row->track();
    }
    setPlaylistShuffle(reinterpret_cast<unsigned int>(list), mode->indexOf(0) != 0);
    if (enabled) EI();
}

const char *PlayListBox::s_className = "PlayListBox";
extern "C" {
    extern const RawClassDesc descListBox = {
        "PlayListBox", (RawWidgetCreateFn)(PlayListBox *(*)(const RawWindowParam *))&PlayListBox::create
    };
    int regListBox[sizeof(RawClassRegistry) / sizeof(int)] = { 0 };
}
DEFINE_WIDGET(PlayListBox)

PlayListBox::PlayListBox(const RawWindowParam *param) : RawWindow(param) {
    int deferred = param->words[4] != 0;
    m_clipChildren = 1;
    list = reinterpret_cast<TrackListView *>(createChildWindow(this, "PlayList", 0, param, 0, 0, 0, 0));
    list->owner = this;
    list->enabled = 1;
    reinterpret_cast<RawWindow *>(list)->setLocalLeft(0.0f);
    reinterpret_cast<RawWindow *>(list)->setLocalTop(0.0f);
    if (!deferred)
        PlayListBox::onRawSlot15(param->words[0]);
}

void PlayListBox::destroy(int flags) {
    resetObjectVptr(this, PlayListBoxDispatch);
    destroyRawWindowBase(this, 0);
    if (flags & 1)
        Object::operator delete(this);
}

void PlayListBox::onRawSlot15(int active) {
    RawWindow::onRawSlot15(active);
    reinterpret_cast<RawWindow *>(list)->onRawSlot15(active);
}

extern "C" void unregisterMusicBoxClasses() {
    reinterpret_cast<RawClassRegistry *>(regListBox)->~RawClassRegistry();
    reinterpret_cast<RawClassRegistry *>(regPlayList)->~RawClassRegistry();
    reinterpret_cast<RawClassRegistry *>(regModeBox)->~RawClassRegistry();
    reinterpret_cast<RawClassRegistry *>(regMusicBoxPop)->~RawClassRegistry();
    reinterpret_cast<RawClassRegistry *>(regMusicBox)->~RawClassRegistry();
}

extern "C" void registerMusicBoxClasses() {
    initRawClassRegistry(regMusicBox, &descMusicBox);
    initRawClassRegistry(regMusicBoxPop, &descMusicBoxPop);
    initRawClassRegistry(regModeBox, &descModeBox);
    initRawClassRegistry(regPlayList, &descPlayList);
    initRawClassRegistry(regListBox, &descListBox);
}

#undef DEFINE_WIDGET

} // namespace gt2k_menu

__asm__(".comm __tiQ29gt2k_menu11PlayListBox,12,8\n"
        ".comm __tiQ29gt2k_menu15PlayMusicBoxPop,12,8\n"
        ".comm __tiQ29gt2k_menu8PlayList,12,8\n"
        ".comm __tiQ29gt2k_menu11PlayModeBox,12,8\n"
        ".comm __tiQ29gt2k_menu12PlayMusicBox,12,8");

extern const VirtualSlot PlayListBoxDispatch[] = {
    { 0, 0, slot___tfQ29gt2k_menu11PlayListBox },
    { 0, 0, slot_destroyPlayListBox },
    { 0, 0, slot_onUpdate__Q29gt2k_menu14RawWindowWave4 },
    { 0, 0, slot_drawClipped__Q29gt2k_menu13RawWindowClip },
    { 0, 0, slot_rawWindowShown__FUi },
    { 0, 0, slot_startItemScript__9gt2k_menuPQ29gt2k_menu4ItemPCv },
    { 0, 0, slot_onScaleHook__Q29gt2k_menu5Image },
    { 0, 0, slot_onStartHook__Q29gt2k_menu10Transitive },
    { 0, 0, slot_onEndHook__Q29gt2k_menu10Transitive },
    { 0, 0, slot_getClassName__CQ29gt2k_menu11PlayListBox },
    { 0, 0, slot_rawWindowSlot10Noop },
    { 0, 0, slot_rawWindowSlot11Noop },
    { 0, 0, slot_rawWindowSlot12Noop },
    { 0, 0, slot_rawWindowDrawThunk__9gt2k_menuPQ29gt2k_menu4Item },
    { 0, 0, slot_drawDebugBounds__Q29gt2k_menu9RawWindow },
    { 0, 0, slot_setPlayListBoxActive },
    { 0, 0, slot_dispatchKeyEvent__Q29gt2k_menu9RawWindow },
    { 0, 0, slot_onKeyEvent__Q29gt2k_menu9RawWindowPQ29gt2k_menu8RawEvent },
    { 0, 0, slot_onNotify__Q29gt2k_menu9RawWindowPQ29gt2k_menu9RawWindowii },
    { 0, 0, slot_relayNotify__Q29gt2k_menu14RawWindowWave4PQ29gt2k_menu9RawWindowT1ii },
    { 0, 0, slot_dispatchNotify__Q29gt2k_menu14RawWindowWave4ii },
    { 0, 0, slot_setFocusTree__Q29gt2k_menu14RawWindowWave4i },
    { 0, 0, slot_setFocus__Q29gt2k_menu9RawWindowi },
    { 0, 0, slot_rawWindowChildAttachedNoop },
    { 0, 0, slot_setRawWindowShown__FUiUi },
};

extern const VirtualSlot PlayListDispatch[] = {
    { 0, 0, slot___tfQ29gt2k_menu8PlayList },
    { 0, 0, slot_destroyPlayList },
    { 0, 0, slot_onUpdate__Q29gt2k_menu14RawWindowWave4 },
    { 0, 0, slot_drawClipped__Q29gt2k_menu13RawWindowClip },
    { 0, 0, slot_rawWindowShown__FUi },
    { 0, 0, slot_startItemScript__9gt2k_menuPQ29gt2k_menu4ItemPCv },
    { 0, 0, slot_onScaleHook__Q29gt2k_menu5Image },
    { 0, 0, slot_onStartHook__Q29gt2k_menu10Transitive },
    { 0, 0, slot_onEndHook__Q29gt2k_menu10Transitive },
    { 0, 0, slot_getClassName__CQ29gt2k_menu8PlayList },
    { 0, 0, slot_updateCursor__Q29gt2k_menu13MusicListViewUlUl },
    { 0, 0, slot_rawWindowSlot11Noop },
    { 0, 0, slot_rawWindowSlot12Noop },
    { 0, 0, slot_rawWindowDrawThunk__9gt2k_menuPQ29gt2k_menu4Item },
    { 0, 0, slot_drawDebugBounds__Q29gt2k_menu9RawWindow },
    { 0, 0, slot_setActive__Q29gt2k_menu12RawListFocusi },
    { 0, 0, slot_dispatchKeyEvent__Q29gt2k_menu9RawWindow },
    { 0, 0, slot_onKeyEvent__Q29gt2k_menu9RawWindowPQ29gt2k_menu8RawEvent },
    { 0, 0, slot_onNotify__Q29gt2k_menu14TrackSelectionPQ29gt2k_menu9RawWindowii },
    { 0, 0, slot_relayNotify__Q29gt2k_menu14RawWindowWave4PQ29gt2k_menu9RawWindowT1ii },
    { 0, 0, slot_dispatchNotify__Q29gt2k_menu14RawWindowWave4ii },
    { 0, 0, slot_updateFocus__Q29gt2k_menu12RawListFocusi },
    { 0, 0, slot_setFocus__Q29gt2k_menu11RawListItemi },
    { 0, 0, slot_appendChild__Q29gt2k_menu12RawListFocusPQ29gt2k_menu9RawWindow },
    { 0, 0, slot_setRawWindowShown__FUiUi },
    { 0, 0, slot_onRawSlot24__Q29gt2k_menu7RawListi },
    { 0, 0, slot_setEnabled__Q29gt2k_menu7RawListi },
    { 0, 0, slot_selectPrev__Q29gt2k_menu7RawList },
    { 0, 0, slot_selectNext__Q29gt2k_menu7RawList },
    { 0, 0, slot_selectListItem },
    { 0, 0, slot_setRawListFocusMode__FUiUi },
    { 0, 0, slot_transferTrackSelection },
    { 0, 0, slot_selectAt__Q29gt2k_menu7RawListi },
    { 0, 0, slot_scrollTo__Q29gt2k_menu7RawListi },
};

extern const VirtualSlot PlayModeBoxDispatch[] = {
    { 0, 0, slot___tfQ29gt2k_menu11PlayModeBox },
    { 0, 0, slot_destroyPlayModeBox },
    { 0, 0, slot_onUpdate__Q29gt2k_menu14RawWindowWave4 },
    { 0, 0, slot_drawClipped__Q29gt2k_menu13RawWindowClip },
    { 0, 0, slot_rawWindowShown__FUi },
    { 0, 0, slot_startItemScript__9gt2k_menuPQ29gt2k_menu4ItemPCv },
    { 0, 0, slot_onScaleHook__Q29gt2k_menu5Image },
    { 0, 0, slot_onStartHook__Q29gt2k_menu10Transitive },
    { 0, 0, slot_onEndHook__Q29gt2k_menu10Transitive },
    { 0, 0, slot_getClassName__CQ29gt2k_menu11PlayModeBox },
    { 0, 0, slot_onRawSlot10__Q29gt2k_menu11PlayModeBox },
    { 0, 0, slot_rawWindowSlot11Noop },
    { 0, 0, slot_rawWindowSlot12Noop },
    { 0, 0, slot_rawWindowDrawThunk__9gt2k_menuPQ29gt2k_menu4Item },
    { 0, 0, slot_drawDebugBounds__Q29gt2k_menu9RawWindow },
    { 0, 0, slot_setActive__Q29gt2k_menu12RawListFocusi },
    { 0, 0, slot_dispatchKeyEvent__Q29gt2k_menu9RawWindow },
    { 0, 0, slot_onKeyEvent__Q29gt2k_menu9RawWindowPQ29gt2k_menu8RawEvent },
    { 0, 0, slot_notifyLoggerList__9gt2k_menuPQ29gt2k_menu9RawWindowT1ii },
    { 0, 0, slot_relayNotify__Q29gt2k_menu14RawWindowWave4PQ29gt2k_menu9RawWindowT1ii },
    { 0, 0, slot_dispatchNotify__Q29gt2k_menu14RawWindowWave4ii },
    { 0, 0, slot_updatePlayModeFocus },
    { 0, 0, slot_setFocus__Q29gt2k_menu11RawListItemi },
    { 0, 0, slot_appendChild__Q29gt2k_menu12RawListFocusPQ29gt2k_menu9RawWindow },
    { 0, 0, slot_setRawWindowShown__FUiUi },
    { 0, 0, slot_onRawSlot24__Q29gt2k_menu7RawListi },
    { 0, 0, slot_setEnabled__Q29gt2k_menu7RawListi },
    { 0, 0, slot_selectPrev__Q29gt2k_menu7RawList },
    { 0, 0, slot_selectNext__Q29gt2k_menu7RawList },
    { 0, 0, slot_selectListItem },
    { 0, 0, slot_syncSelection__Q29gt2k_menu13MusicListViewUi },
    { 0, 0, slot_moveListItem },
    { 0, 0, slot_selectAt__Q29gt2k_menu7RawListi },
    { 0, 0, slot_scrollTo__Q29gt2k_menu7RawListi },
};

extern const VirtualSlot PlayMusicBoxPopDispatch[] = {
    { 0, 0, slot___tfQ29gt2k_menu15PlayMusicBoxPop },
    { 0, 0, slot_destroyPlayMusicBoxPop },
    { 0, 0, slot_onUpdate__Q29gt2k_menu14RawWindowWave4 },
    { 0, 0, slot_drawClipped__Q29gt2k_menu13RawWindowClip },
    { 0, 0, slot_rawWindowShown__FUi },
    { 0, 0, slot_startItemScript__9gt2k_menuPQ29gt2k_menu4ItemPCv },
    { 0, 0, slot_onScaleHook__Q29gt2k_menu5Image },
    { 0, 0, slot_onStartHook__Q29gt2k_menu10Transitive },
    { 0, 0, slot_onEndHook__Q29gt2k_menu10Transitive },
    { 0, 0, slot_getClassName__CQ29gt2k_menu15PlayMusicBoxPop },
    { 0, 0, slot_onRawSlot10__Q29gt2k_menu15PlayMusicBoxPop },
    { 0, 0, slot_rawWindowSlot11Noop },
    { 0, 0, slot_rawWindowSlot12Noop },
    { 0, 0, slot_rawWindowDrawThunk__9gt2k_menuPQ29gt2k_menu4Item },
    { 0, 0, slot_drawDebugBounds__Q29gt2k_menu9RawWindow },
    { 0, 0, slot_setActive__Q29gt2k_menu12RawListFocusi },
    { 0, 0, slot_dispatchKeyEvent__Q29gt2k_menu9RawWindow },
    { 0, 0, slot_onKeyEvent__Q29gt2k_menu9RawWindowPQ29gt2k_menu8RawEvent },
    { 0, 0, slot_onNotify__Q29gt2k_menu12PlayMusicBoxPQ29gt2k_menu9RawWindowii },
    { 0, 0, slot_relayNotify__Q29gt2k_menu14RawWindowWave4PQ29gt2k_menu9RawWindowT1ii },
    { 0, 0, slot_dispatchNotify__Q29gt2k_menu14RawWindowWave4ii },
    { 0, 0, slot_setTuningOwnerFlag__FUiUi },
    { 0, 0, slot_setFocus__Q29gt2k_menu11RawListItemi },
    { 0, 0, slot_appendChild__Q29gt2k_menu12RawListFocusPQ29gt2k_menu9RawWindow },
    { 0, 0, slot_setRawWindowShown__FUiUi },
    { 0, 0, slot_onRawSlot24__Q29gt2k_menu7RawListi },
    { 0, 0, slot_setEnabled__Q29gt2k_menu7RawListi },
    { 0, 0, slot_selectPrev__Q29gt2k_menu7RawList },
    { 0, 0, slot_selectNext__Q29gt2k_menu7RawList },
    { 0, 0, slot_selectListItem },
    { 0, 0, slot_setRawListFocusMode__FUiUi },
    { 0, 0, slot_moveListItem },
    { 0, 0, slot_selectAt__Q29gt2k_menu7RawListi },
    { 0, 0, slot_scrollTo__Q29gt2k_menu7RawListi },
};

extern const VirtualSlot PlayMusicBoxDispatch[] = {
    { 0, 0, slot___tfQ29gt2k_menu12PlayMusicBox },
    { 0, 0, slot__$_Q29gt2k_menu12PlayMusicBox },
    { 0, 0, slot_onUpdate__Q29gt2k_menu14RawWindowWave4 },
    { 0, 0, slot_drawClipped__Q29gt2k_menu13RawWindowClip },
    { 0, 0, slot_rawWindowShown__FUi },
    { 0, 0, slot_startItemScript__9gt2k_menuPQ29gt2k_menu4ItemPCv },
    { 0, 0, slot_onScaleHook__Q29gt2k_menu5Image },
    { 0, 0, slot_onStartHook__Q29gt2k_menu10Transitive },
    { 0, 0, slot_onEndHook__Q29gt2k_menu10Transitive },
    { 0, 0, slot_getClassName__CQ29gt2k_menu12PlayMusicBox },
    { 0, 0, slot_onRawSlot10__Q29gt2k_menu12PlayMusicBox },
    { 0, 0, slot_rawWindowSlot11Noop },
    { 0, 0, slot_rawWindowSlot12Noop },
    { 0, 0, slot_rawWindowDrawThunk__9gt2k_menuPQ29gt2k_menu4Item },
    { 0, 0, slot_drawDebugBounds__Q29gt2k_menu9RawWindow },
    { 0, 0, slot_setActive__Q29gt2k_menu12RawListFocusi },
    { 0, 0, slot_dispatchKeyEvent__Q29gt2k_menu9RawWindow },
    { 0, 0, slot_onKeyEvent__Q29gt2k_menu9RawWindowPQ29gt2k_menu8RawEvent },
    { 0, 0, slot_onNotify__Q29gt2k_menu12PlayMusicBoxPQ29gt2k_menu9RawWindowii },
    { 0, 0, slot_relayNotify__Q29gt2k_menu14RawWindowWave4PQ29gt2k_menu9RawWindowT1ii },
    { 0, 0, slot_dispatchNotify__Q29gt2k_menu14RawWindowWave4ii },
    { 0, 0, slot_onRawStateChange__Q29gt2k_menu12PlayMusicBox },
    { 0, 0, slot_setFocus__Q29gt2k_menu11RawListItemi },
    { 0, 0, slot_appendChild__Q29gt2k_menu12RawListFocusPQ29gt2k_menu9RawWindow },
    { 0, 0, slot_setRawWindowShown__FUiUi },
    { 0, 0, slot_onRawSlot24__Q29gt2k_menu7RawListi },
    { 0, 0, slot_setEnabled__Q29gt2k_menu7RawListi },
    { 0, 0, slot_selectPrev__Q29gt2k_menu7RawList },
    { 0, 0, slot_selectNext__Q29gt2k_menu7RawList },
    { 0, 0, slot_selectListItem },
    { 0, 0, slot_setRawListFocusMode__FUiUi },
    { 0, 0, slot_moveListItem },
    { 0, 0, slot_selectAt__Q29gt2k_menu7RawListi },
    { 0, 0, slot_scrollTo__Q29gt2k_menu7RawListi },
};

extern "C" {

extern int rtti_ti_PlayListBox[3] __asm__("__tiQ29gt2k_menu11PlayListBox");
void *rtti_tf_PlayListBox() __asm__("__tfQ29gt2k_menu11PlayListBox");
void *rtti_tf_PlayListBox() {
    if (!rtti_ti_PlayListBox[0]) {
        rtti_base_tf_RawWindow();
        __rtti_si(rtti_ti_PlayListBox, "Q29gt2k_menu11PlayListBox", rtti_base_ti_RawWindow);
    }
    return rtti_ti_PlayListBox;
}

void isPlayListPopupVisible(char *windowObj) {
    reinterpret_cast<gt2k_menu::PlayList *>(windowObj)->m_popup->isHierarchyVisible();
}

extern int rtti_ti_PlayList[3] __asm__("__tiQ29gt2k_menu8PlayList");
void *rtti_tf_PlayList() __asm__("__tfQ29gt2k_menu8PlayList");
void *rtti_tf_PlayList() {
    if (!rtti_ti_PlayList[0]) {
        rtti_base_tf_RawList();
        __rtti_si(rtti_ti_PlayList, "Q29gt2k_menu8PlayList", rtti_base_ti_RawList);
    }
    return rtti_ti_PlayList;
}

extern int rtti_ti_PlayModeBox[3] __asm__("__tiQ29gt2k_menu11PlayModeBox");
void *rtti_tf_PlayModeBox() __asm__("__tfQ29gt2k_menu11PlayModeBox");
void *rtti_tf_PlayModeBox() {
    if (!rtti_ti_PlayModeBox[0]) {
        rtti_base_tf_RawList();
        __rtti_si(rtti_ti_PlayModeBox, "Q29gt2k_menu11PlayModeBox", rtti_base_ti_RawList);
    }
    return rtti_ti_PlayModeBox;
}

extern int rtti_ti_PlayMusicBox[3] __asm__("__tiQ29gt2k_menu12PlayMusicBox");
void *rtti_tf_PlayMusicBox() __asm__("__tfQ29gt2k_menu12PlayMusicBox");

extern int rtti_ti_PlayMusicBoxPop[3] __asm__("__tiQ29gt2k_menu15PlayMusicBoxPop");
void *rtti_tf_PlayMusicBoxPop() __asm__("__tfQ29gt2k_menu15PlayMusicBoxPop");
void *rtti_tf_PlayMusicBoxPop() {
    if (!rtti_ti_PlayMusicBoxPop[0]) {
        rtti_tf_PlayMusicBox();
        __rtti_si(rtti_ti_PlayMusicBoxPop, "Q29gt2k_menu15PlayMusicBoxPop", rtti_ti_PlayMusicBox);
    }
    return rtti_ti_PlayMusicBoxPop;
}

}

gt2k_menu::MusicTrackId *playMusicBoxTrack(unsigned int box) {
    return &reinterpret_cast<gt2k_menu::PlayMusicBox *>(box)->m_track;
}

extern "C" {

void *rtti_tf_PlayMusicBox() {
    if (!rtti_ti_PlayMusicBox[0]) {
        rtti_base_tf_RawList();
        __rtti_si(rtti_ti_PlayMusicBox, "Q29gt2k_menu12PlayMusicBox", rtti_base_ti_RawList);
    }
    return rtti_ti_PlayMusicBox;
}

}
