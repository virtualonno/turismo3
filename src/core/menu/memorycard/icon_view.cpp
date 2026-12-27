#pragma implementation "icon_view_deferred.h"
#define GT3_EMIT_MEMORYCARD_CONTROL_RTTI
#define GT3_EMIT_MEMORYCARD_MANAGER_BASE_RTTI
#include "core/menu/operator_base.h"
#include "core/garage/reguration_result.h"
#include "core/garage/garage_car_list.h"
#include "core/garage/garage_wheel_list.h"
#include "core/menu/operator_list.h"
#include "core/menu/smart_index_double_range.h"
#include "core/menu/memorycard_file_list_type.h"
#include "core/menu/memorycard/file_manager.h"
#include "core/menu/memorycard_manager_base_type.h"
#include "core/menu/memorycard_menu_item_list_type.h"
#include "core/menu/memorycard/control.h"
#include "core/menu/memorycard_control_type.h"
#include "core/garage/save_summary.h"
#include "core/graphics/pgl.h"
#include "core/menu/item_state.h"
#include "core/menu/memorycard/card_file_base.h"
#include "core/menu/memorycard/display_file.h"
#include "core/menu/memorycard/file.h"
#include "core/menu/memorycard/icon_draw.h"
#include "core/menu/memorycard/labels.h"
#include "core/menu/object.h"
#include "core/menu/page_resources.h"
#include "core/menu/widget_record.h"
#include "core/race/race_database.h"
#include "core/race/race_units.h"
#include "core/save/memory_card.h"
#include "core/system/audio_rpc.h"
#include "core/system/iop_load_module.h"
#include "core/system/pdistd_print_format.h"
#include "core/system/video_mode.h"
#include "core/system/virtual_slot.h"
#include "gt3/edition.h"
#include <string.h>

extern void formatCreditsString(char *out, long long value);
extern void formatResultTime(char *buf, int value);
extern void formatResultSpeed(char *buf, float value);
extern void formatMcDateComponents(char *buf, unsigned int day, unsigned int month, unsigned int year, int full);
extern const char *getMcTrackPrefix(unsigned long key);
extern const char *getMcTrackSuffix(unsigned long key);
extern const char *raceCategoryDescription(RaceDatabaseView *view, unsigned long key);

namespace gt2k_menu { class TextBox; }
gt2k_menu::TextBox *createNameEntryTextBox(void *owner, const void *def, int unused, const void *arg);

extern "C" {
void showSelectedCardFile(gt2k_menu::MemorycardSlot *, int, gt2k_menu::IconDrawParams *);
void *findPageItemResourceTexture__FUiUi(unsigned, unsigned);
extern const char *MemoryCardTranslations[];
extern const char progressFormat[];
extern const char *gameLabels[6];

const gt2k_menu::MemorycardGT3File::Metadata *getMcGameMetadata__FPQ29gt2k_menu17MemorycardControlPc(
    gt2k_menu::MemorycardControl *control, char *out);
const gt2k_menu::MemorycardGT3File::Metadata *getMcReplayMetadata__FPQ29gt2k_menu17MemorycardControlPc(
    gt2k_menu::MemorycardControl *control, char *out);
const gt2k_menu::MemorycardGT3File::Metadata *getMcBestlapMetadata__FPQ29gt2k_menu17MemorycardControlPc(
    gt2k_menu::MemorycardControl *control, char *out);
const gt2k_menu::MemorycardGT3File::Metadata *getMcSettingMetadata__FPQ29gt2k_menu17MemorycardControlPc(
    gt2k_menu::MemorycardControl *control, char *out);
void copySaveComment(gt2k_menu::MemorycardControl *control, char *out);
void copySaveRaceCode(gt2k_menu::MemorycardControl *control, char *out);
void copySelectionLabel(gt2k_menu::MemorycardControl *control, char *out);
void copyTitleFirstLine(void *control, char *out);
void copyGameLicense(void *cardObj, char *out);
void formatGameCompletion(void *control, char *out);
void formatReplayLaps(void *control, char *out);
void copyReplayCourseName(gt2k_menu::MemorycardControl *control, char *out);
void copyBestlapCourseName(gt2k_menu::MemorycardControl *control, char *out);
void copySettingCourseName(gt2k_menu::MemorycardControl *control, char *out);
}

namespace gt2k_menu {

extern const char g_mcTrackSep[];
void formatInsertCardPrompt(void *, char *out);
class CallbackText;
CallbackText *createCallbackText(void *owner, unsigned int a, int unused, unsigned int b,
                                 void (*callback)(void *, char *, int), int flag);

struct CardTitleControl;
struct IconGridItem;
struct SlotTitle;
struct TitleView;
struct ProgressBar;
struct SingleIconView;
struct IconView;

void formatSelectedFileSize(MemorycardControl *control, char *text);
void getMcModifiedDate(MemorycardControl *ctrl, char *buf);
void getMcCreatedDate(MemorycardControl *ctrl, char *buf);
void selectedTitleSuffix(MemorycardControl *control, char *out);
void getMcGameCompletionText(MemorycardControl *ctrl, char *buf);
void getMcGameCreditsText(MemorycardControl *ctrl, char *buf);
void getMcGameDaysText(MemorycardControl *ctrl, char *buf);
void getMcReplayCountText(MemorycardControl *ctrl, char *buf);
void getMcReplayTrackName(MemorycardControl *ctrl, char *buf);
void getMcReplayPowerText(MemorycardControl *ctrl, char *buf);
void getMcBestlapValueText(MemorycardControl *ctrl, char *buf);
void getMcBestlapTrackName(MemorycardControl *ctrl, char *buf);
void getMcBestlapPowerText(MemorycardControl *ctrl, char *buf);
void getMcBestlapWeightText(MemorycardControl *ctrl, char *buf);
void getMcSettingTrackName(MemorycardControl *ctrl, char *buf);
void getMcSettingPowerText(MemorycardControl *ctrl, char *buf);
void formatFirstCardFreeSpace(void *control, void *text, void *context);
void formatSecondCardFreeSpace(void *control, void *text, void *context);
#if GT3_LOCALIZED_TEXT
void clearSlotTitle(MemorycardControl *, char *text, int);
#endif
SlotTitle *createSlotTitle(CardTitleControl *owner, unsigned resources, unsigned, unsigned id, int second);
TitleView *createTitleView(CardTitleControl *owner, unsigned resources, unsigned, unsigned id);
ProgressBar *createProgressBar(MemorycardControl *owner, unsigned resources, unsigned, unsigned id);
SingleIconView *createSingleIconView(MemorycardControl *control, unsigned resources, unsigned, unsigned id,
                                     int placement);
IconView *createIconView(MemorycardControl *control, unsigned resources, unsigned, const IconGridItem *grid,
                         int second);

struct CardTitleControl {
#if !GT3_SAVED_GAME_RESUME
    char prefix[0x30558];
#else
    char prefix[0x30628];
#endif
    char slots[132];
    int mode;
};

struct CardTweenState {
#if !GT3_SAVED_GAME_RESUME
    char reserved[0x30684];
#else
    char reserved[0x30754];
#endif
    float x, y, alternateX, alternateY, progress, target;
};

struct IconGridItem {
    unsigned char fields[80];
    float width, height;
};

inline void applyIconTint(float *color, float r, float g, float b, float a) {
    color[0] = r;
    color[1] = g;
    color[2] = b;
    color[3] = a;
}

inline void copyLabelLayout(Transitive *to, Transitive *from) {
    to->m_posX.setPosition(from->m_posX.getPosition());
    to->m_posY.setPosition(from->m_posY.getPosition());
    to->m_scaleX = from->m_scaleX;
    to->m_scaleY = from->m_scaleY;
}

struct CardIconFile {
    void *links[2];
    const VirtualSlot *vtable;
    CardIconFile *clone() {
        const VirtualSlot &slot = vtable[5];
        return reinterpret_cast<CardIconFile *(*)(void *)>(slot.function)(
            reinterpret_cast<char *>(this) + slot.adjust);
    }
    void releaseIcon(int arg) {
        const VirtualSlot &slot = vtable[14];
        reinterpret_cast<void (*)(void *, int)>(slot.function)(
            reinterpret_cast<char *>(this) + slot.adjust, arg);
    }
    void drawIcon(const IconDrawParams *params) {
        const VirtualSlot &slot = vtable[15];
        reinterpret_cast<void (*)(void *, const IconDrawParams *)>(slot.function)(
            reinterpret_cast<char *>(this) + slot.adjust, params);
    }
};

// The operation pages show the chosen file's icon where the previous page left it.
enum IconPlacement {
    IconAtSelection = 0,
    IconAtView = 1,
    IconWhileWorking = 2
};

void clipBoxLeft(float y, float height);
void restoreClip();

struct IconView : Item {
    MemorycardScreen *screen;
    MemorycardControl *control;
    MemorycardSlot *slot;
    MemorycardIconSet icons;
    float elapsed;
    MenuSpring scroll;
    float width, height, stepX, stepY, insetX, insetY;
    int columns, rows;
    float pulse;
    MenuColor color;
    IconView(const IconGridItem *grid, int data, MemorycardScreen *owner, MemorycardControl *state,
             MemorycardSlot *cardSlot, PageResources *resources)
        : Item(reinterpret_cast<int>(grid), data), screen(owner), control(state), slot(cardSlot), icons(*resources),
          color(0.502f, 0.502f, 0.502f, 0.502f) {
        setText("");
        color.copyFrom(reinterpret_cast<MenuColor *>(m_colors[0]));
        // Spread the columns evenly, with the same gap at both edges and between rows.
        int count = cardSlot->getManager()->pageSize();
        Item *icon = &icons.items[1];
        columns = count;
        width = icon->m_scaleX;
        height = icon->m_scaleY;
        float gap = (grid->width - width * count) / (count + 1);
        stepX = gap + width;
        insetX = gap + width * 0.5f;
        stepY = stepX;
        insetY = insetX;
        rows = static_cast<int>(grid->height / stepX) + 2;
        slot->setPage(0);
        int cells = columns * rows;
        slot->getManager()->setPendingIndex(cells);
        extern float call_IconView_scrollTarget(IconView *) __asm__("scrollTarget__Q29gt2k_menu8IconView");
        scroll.setPosition(call_IconView_scrollTarget(this));
        elapsed = 0.0f;
        pulse = 0.0f;
    }
    inline float computeScrollTarget() {
        MemorycardSlot *selected = slot;
        int pageSize = selected->getManager()->pageSize();
        float target = (selected->m_selection / pageSize) * stepY;
        float low = m_scaleY * 0.5f - insetY;
        MemorycardSlot *last = slot;
        int count = last->entryCount();
        int lastRow = (count - 1) / last->getManager()->pageSize();
        float halfHeight = m_scaleY * 0.5f;
        float high = lastRow * stepY - halfHeight + insetY;
        if (target > high) target = high;
        if (target < low) target = low;
        return target;
    }
    virtual void onUpdate() {
        Item::onUpdate();
        elapsed += 1.0f / VideoFrameRate;
        if (elapsed > 86400.0f) elapsed = 0.0f;
        float target = computeScrollTarget();
        scroll.lerp(target, 0.3f);
        slot->setPage(static_cast<int>(target - m_scaleY * 0.5f) / stepY);
        float scale = !slot->m_active ? 0.3f : 1.0f;
        MenuColor *rgba = &color;
        float r = rgba->r * scale, g = rgba->g * scale, b = rgba->b * scale, a = rgba->a;
        applyIconTint(m_colors[0], r, g, b, a);
        applyIconTint(m_colors[1], r, g, b, a);
        applyIconTint(m_colors[2], r, g, b, a);
        applyIconTint(m_colors[3], r, g, b, a);
        pulse -= 2.0f / VideoFrameRate;
        if (pulse < 0.0f) pulse = 1.0f;
    }
    virtual void onDraw() {
        Item::onDraw();
        if (!slot->getManager()->isPS2Card()) {
// Later releases translate this label.
#if !GT3_LOCALIZED_TEXT
            setText("NO MEMORY CARD(PS2)");
#else
            setText(MemoryCardTranslations[0]);
#endif
            return;
        }
        setText("");
        clipBoxLeft(m_posY.getPosition(), m_scaleY);
        IconDrawParams p;
        p.icons = &icons;
        p.variant = 0;
        p.y = 0.0f;
        p.x = 0.0f;
        p.color.r = p.color.g = p.color.b = p.color.a = 1.0f;
        p.time = elapsed;
        p.width = width;
        p.height = height;

        float x = m_posX.getPosition() - m_scaleX * 0.5f + insetX;
        float y = m_posY.getPosition() - scroll.getPosition();
        int active = slot->m_active;
        int selected = slot->m_selection;
        int count = slot->entryCount();
        int first = slot->m_index * columns;
        int end = first + columns * rows;
        for (int i = first; i < end; ++i) {
            if (active && i == selected) continue;
            drawCell(i, x, y, &p, active, 0, count);
        }
        // Draw the highlighted cell last so its pulse overlays the grid.
        if (active)
            drawCell(selected, x, y, &p, active, 1, 0x40000000);
        restoreClip();
    }
    inline float scrollTarget();
    void drawCell(int index, float x, float y, IconDrawParams *params, int active, int selected, int count) {
        float px = x + (index & (columns - 1)) * stepX;
        float py = y + (index / columns) * stepY;
        params->x = px;
        params->y = py;
        if (selected) {
            control->m_savedViewX = px;
            control->m_savedViewY = py;
        }
        int valid = index < count;
        float shade = valid && slot->isVisible(index) ? 0.5f : 0.25f;
        if (!active) shade *= 0.3f;
        params->color.r = shade;
        params->color.g = shade;
        params->color.b = shade;
        params->color.a = 0.5f;
        if (valid) {
            showSelectedCardFile(slot, index, params);
        } else {
            MemorycardIconSet *set = &icons;
            set->setColor(shade, shade, shade, 0.5f);
            set->setSize(width, height);
            set->setPosition(px, py);
            set->draw(12);
        }
        if (selected && !*reinterpret_cast<int *>(slot->m_scroll + 8)) {
            pglAlphaFunc(72, 1.0f);
            MemorycardIconSet *set = &icons;
            set->setColor(1.0f, 1.0f, 1.0f, pulse * 0.25f);
            set->setSize(width, height);
            set->setPosition(px, py);
            set->draw(13);
            pglAlphaFunc(68, 1.0f);
        }
    }
};

struct SingleIconView : Item {
    MemorycardControl *state;
    MemorycardIconSet icons;
    CardIconFile *file;
    int owned;
    float x, y, width, height, elapsed;
    int mode;
    virtual void onUpdate() __asm__("animate__Q29gt2k_menu11CardPreview");
    virtual void onDraw();
    // The working page outlives the card's file list, so it keeps its own copy.
    void setFile(CardIconFile *source) {
        if (source && mode == IconWhileWorking) {
            file = source->clone();
            owned = 1;
        } else {
            file = source;
            owned = 0;
        }
    }
    SingleIconView(int id, int data, MemorycardControl *control, PageResources *resources, int placement)
        : Item(id, data), state(control), icons(*resources), file(0), owned(0), mode(placement) {
        switch (mode) {
        case IconAtSelection: {
            float viewX = state->m_viewX;
            float viewY = state->m_viewY;
            x = state->m_savedViewX;
            y = state->m_savedViewY;
            if (x == viewX && y == viewY) {
                width = m_scaleX;
                height = m_scaleY;
            } else {
                Item *icon = &icons.items[1];
                width = icon->m_scaleX;
                height = icon->m_scaleY;
            }
            break;
        }
        case IconAtView:
            x = state->m_viewX;
            y = state->m_viewY;
            width = m_scaleX;
            height = m_scaleY;
            break;
        case IconWhileWorking:
            x = state->m_iconX;
            y = state->m_iconY;
            width = m_scaleX;
            height = m_scaleY;
            break;
        }
        elapsed = 0.0f;
        MemorycardSlot *slot = state->currentSlot();
        if (slot && slot->m_active)
            setFile(reinterpret_cast<CardIconFile *>(slot->fileAt(slot->m_selection)));
    }
    virtual ~SingleIconView();
};

inline SingleIconView::~SingleIconView() {
    if (file && owned) {
        file->releaseIcon(1);
        if (file) {
            const VirtualSlot &slot = file->vtable[1];
            reinterpret_cast<void (*)(void *, int)>(slot.function)(
                reinterpret_cast<char *>(file) + slot.adjust, 3);
        }
    }
}

inline void SingleIconView::onUpdate() {
    Item::onUpdate();
    elapsed += 1.0f / VideoFrameRate;
    if (elapsed > 86400.0f) elapsed = 0.0f;
    float tx = 0.0f, ty = 0.0f;
    switch (mode) {
    case 0:
        tx = reinterpret_cast<CardTweenState *>(state)->x;
        ty = reinterpret_cast<CardTweenState *>(state)->y;
        break;
    case 1:
    case 2:
        tx = reinterpret_cast<CardTweenState *>(state)->alternateX;
        ty = reinterpret_cast<CardTweenState *>(state)->alternateY;
        break;
    }
    x += (tx - x) * 0.1f;
    y += (ty - y) * 0.1f;
    width += (m_scaleX - width) * 0.1f;
    height += (m_scaleY - height) * 0.1f;
}

inline void SingleIconView::onDraw() {
    Item::onDraw();
    float alpha = m_alpha * 0.5f;
    IconDrawParams p;
    p.icons = &icons;
    p.time = elapsed;
    p.variant = mode != 0;
    p.width = width;
    p.height = height;
    p.x = x;
    p.y = y;
    p.color.r = 0.5f;
    p.color.g = 0.5f;
    p.color.b = 0.5f;
    p.color.a = alpha;
    if (!owned && reinterpret_cast<CardIconFile *>(state->selectedFile()) != file)
        file = 0;
    if (alpha > 1.0f / 128 && file)
        file->drawIcon(&p);
}

struct ProgressBar : Item {
    Item *bar;
    float progress;
    MemorycardControl *control;
    ProgressBar(int id, int data, unsigned resources, MemorycardControl *owner)
        : Item(id, data), control(owner) {
        bar = new Item("active_progress_bar", reinterpret_cast<void *>(resources));
        Item *child = bar;
        child->m_scaleX = 0.0f;
        child->m_scaleY = m_scaleY;
        child->m_posX.setPosition(m_scaleX * 0.5f);
        child->m_posY.setPosition(0.0f);
        float z = m_priority;
        *reinterpret_cast<float *>(reinterpret_cast<char *>(child) + 24) = z + 1.0f;
        child->attachTo(this);
        bar->m_anchor = this;
        bar->m_anchorAxes = 3;
        progress = 0.0f;
    }
    virtual void onUpdate() __asm__("animate__Q29gt2k_menu15CardProgressBar");
};

inline void ProgressBar::onUpdate() {
    CardTweenState *state = reinterpret_cast<CardTweenState *>(control);
    float current = state->progress;
    float target = state->target;
    if (progress < current) progress += (target - progress) * 0.4f;
    else progress += (target - progress) * 0.01f;
    if (current == target && current >= 0.9999f) progress = target;
    bar->m_scaleX = m_scaleX * progress;
    bar->m_posX.setPosition((bar->m_scaleX - m_scaleX) * 0.5f);
    bar->m_alpha = m_alpha;
}

struct TitleView : Item {
    Item label;
    TitleView(unsigned, void *, void *, unsigned, CardTitleControl *);
    virtual void onDraw() __asm__("drawTitleView");
};

inline void TitleView::onDraw() {
    label.Item::onDraw();
}

struct SlotTitle : Item {
    struct Tint {
        float c[4];
        Tint() { c[0] = 0.502f; c[1] = 0.502f; c[2] = 0.502f; c[3] = 0.502f; }
        void copy(const float *base) {
            c[0] = base[0];
            c[1] = base[1];
            c[2] = base[2];
            c[3] = base[3];
        }
    } tint;
    struct SlotState { int values[3]; int active; } *slot;
    SlotTitle(int id, int data, void *target) : Item(id, data), slot(static_cast<SlotState *>(target)) {
        tint.copy(m_colors[0]);
    }
    virtual void onUpdate() __asm__("tint__Q29gt2k_menu13CardSlotLabel");
};

inline void SlotTitle::onUpdate() {
    Item::onUpdate();
    float scale = !slot->active ? 0.3f : 1.0f;
    float *rgba = tint.c;
    float r = rgba[0] * scale, g = rgba[1] * scale, b = rgba[2] * scale, a = rgba[3];
    applyIconTint(m_colors[0], r, g, b, a);
    applyIconTint(m_colors[1], r, g, b, a);
    applyIconTint(m_colors[2], r, g, b, a);
    applyIconTint(m_colors[3], r, g, b, a);
}

extern const char *cardTitleResources[];

/* Title pictures by page mode, starting with mode 16. */
const char *cardTitleResources[] = {
    "title_save_replay", "title_load_replay", "title_save_ghost", "title_load_ghost",
    "title_save_ghost", "title_load_ghost", "title_save_setting", "title_load_setting",
    "title_file_operation", "title_save_game", "title_load_game"
};

#if !GT3_CONVERTED_UNITS
#define WEIGHT_FORMAT "%d kg"
#else
#define WEIGHT_FORMAT "%dkg"
#endif

struct McDateStamp {
    unsigned char resv2;
    unsigned char sec;
    unsigned char min;
    unsigned char hour;
    unsigned char day;
    unsigned char month;
    unsigned short year;
};

struct McFileDateView {
    unsigned char pad[0x18];
    McDateStamp created;
    McDateStamp modified;
};

struct McGameMetaView {
    unsigned char pad0[0x08];
    long long credits;
    int days;
    unsigned char pad1[4];
    int completion;
};

struct McReplayMetaView {
    unsigned char pad0[0x08];
    int count;
    unsigned char pad1[4];
    unsigned long trackKey;
    unsigned char pad2[0x0c];
    float power;
};

struct McBestlapMetaView {
    unsigned char pad0[0x08];
    union {
        int time;
        float speed;
    } value;
    unsigned char pad1[4];
    unsigned long trackKey;
    unsigned char pad2[0x08];
    float power;
    float weight;
    unsigned char pad3[0x2c];
    int mode;
};

struct McSettingMetaView {
    unsigned char pad0[0x08];
    unsigned long trackKey;
    unsigned char pad1[8];
    float power;
};

struct FileStatusView {
    void *links[2];
    const VirtualSlot *vtable;
    bool ready() {
        const VirtualSlot &slot = vtable[6];
        return reinterpret_cast<bool (*)(void *)>(slot.function)(
            reinterpret_cast<char *>(this) + slot.adjust);
    }
};

struct FileTitle : pCell {
    virtual void slot4();
    virtual void slot5();
    virtual void slot6();
    virtual void slot7();
    virtual const char *title();
    virtual int lineBreak();
};

void formatSelectedFileSize(MemorycardControl *control, char *text) {
    MemorycardFile *file = control->selectedFile();
    if (file) {
        int size = file->status();
        if (size == -1) {
            strcpy(text, FILE_READING_LABEL);
        } else if (size == -2) {
            strcpy(text, FILE_BROKEN_LABEL);
        } else if (size == -3) {
            strcpy(text, "----");
        } else {
            formatCreditsString(text, size);
            strcat(text, "KB");
        }
    } else {
        text[0] = '\0';
    }
}

void formatMcDate(char *buf, const unsigned char *date) {
// Japan always prints YYYY/MM/DD; export releases use the localized date formatter.
#if !GT3_LOCALIZED_TEXT
    if (*reinterpret_cast<const unsigned short *>(date + 6) >= 2000)
        pdistd::sprintf(buf, "%04d/%02d/%02d", *reinterpret_cast<const unsigned short *>(date + 6), date[5], date[4]);
    else
        strcpy(buf, "----/--/--");
#else
    unsigned int day = date[4];
    unsigned int month = date[5];
    unsigned int year = *(const unsigned short *)(date + 6);
    formatMcDateComponents(buf, day, month, year, 1);
#endif
}

void getMcModifiedDate(MemorycardControl *ctrl, char *buf) {
    MemorycardFile *file = ctrl->selectedFile();
    if (file != 0) {
        const McFileDateView *view = reinterpret_cast<const McFileDateView *>(file);
        formatMcDate(buf, reinterpret_cast<const unsigned char *>(&view->modified));
    } else {
        buf[0] = '\0';
    }
}

extern "C" void copySaveComment(MemorycardControl *control, char *out) {
    MemorycardFile *file = control->selectedFile();
    MemorycardGT3File *typed = dynamic_cast<MemorycardGT3File *>(file);
    if (!typed || !reinterpret_cast<FileStatusView *>(file)->ready()) {
        *out = 0;
        return;
    }
    strncpy(out, (const char *)typed + 600, 16);
    out[16] = 0;
}

extern "C" void copySaveRaceCode(MemorycardControl *control, char *out) {
    MemorycardFile *file = control->selectedFile();
    MemorycardGT3File *typed = dynamic_cast<MemorycardGT3File *>(file);
    if (!typed || !reinterpret_cast<FileStatusView *>(file)->ready()) {
        *out = 0;
        return;
    }
    strncpy(out, (const char *)typed + 617, 24);
    out[24] = 0;
}

void getMcCreatedDate(MemorycardControl *ctrl, char *buf) {
    MemorycardFile *file = ctrl->selectedFile();
    if (file != 0) {
        const McFileDateView *view = reinterpret_cast<const McFileDateView *>(file);
        formatMcDate(buf, reinterpret_cast<const unsigned char *>(&view->created));
    } else {
        buf[0] = '\0';
    }
}

// Says whether the selected file is copy protected.
extern "C" void copySelectionLabel(MemorycardControl *control, char *out) {
    MemorycardFile *file = control->selectedFile();
    if (file) {
        if (entryOf(cardFile(file))->record.copyProtected())
            strcpy(out, COPY_PROTECT_YES_LABEL);
        else
            strcpy(out, COPY_PROTECT_NO_LABEL);
    } else {
        *out = 0;
    }
}

extern "C" void copyTitleFirstLine(void *control, char *out) {
    DisplayFile *file = reinterpret_cast<DisplayFile *>(
        static_cast<MemorycardControl *>(control)->selectedFile());
    if (file) {
        int size = file->titleSize();
        strncpy(out, file->title(), size);
        out[size] = 0;
    } else {
        *out = 0;
    }
}

void selectedTitleSuffix(MemorycardControl *control, char *out) {
    FileTitle *file = reinterpret_cast<FileTitle *>(control->selectedFile());
    if (file) {
        int offset = file->lineBreak();
        const char *text = file->title();
        if (offset < (int)strlen(text)) {
            strncpy(out, text + offset, 32);
            out[32] = 0;
            return;
        }
    }
    out[0] = 0;
}

extern "C" {
// The license a saved game shows, from the first to the dirt license.
const char *gameLabels[6] = { "B", "A", "IB", "IA", "S", "D" };
}

extern "C" void copyGameLicense(void *cardObj, char *out) {
    const int *metadata = reinterpret_cast<const int *>(
        getMcGameMetadata__FPQ29gt2k_menu17MemorycardControlPc(
            static_cast<MemorycardControl *>(cardObj), out));
    if (metadata) {
        unsigned index = metadata[5];
        if (index < 6)
            strcpy(out, gameLabels[index]);
        else
            *out = 0;
    }
}

void getMcGameCompletionText(MemorycardControl *ctrl, char *buf) {
    const McGameMetaView *meta = reinterpret_cast<const McGameMetaView *>(
        getMcGameMetadata__FPQ29gt2k_menu17MemorycardControlPc(ctrl, buf));
    if (meta != 0) {
        formatCreditsString(buf, meta->completion);
    }
}

void getMcGameCreditsText(MemorycardControl *ctrl, char *buf) {
    const McGameMetaView *meta = reinterpret_cast<const McGameMetaView *>(
        getMcGameMetadata__FPQ29gt2k_menu17MemorycardControlPc(ctrl, buf));
    if (meta != 0) {
        formatCreditsString(buf, meta->credits);
    }
}

void getMcGameDaysText(MemorycardControl *ctrl, char *buf) {
    const McGameMetaView *meta = reinterpret_cast<const McGameMetaView *>(
        getMcGameMetadata__FPQ29gt2k_menu17MemorycardControlPc(ctrl, buf));
    if (meta != 0) {
        formatCreditsString(buf, meta->days);
    }
}

extern "C" const char progressFormat[] = "%d.%01d%%";

extern "C" void formatGameCompletion(void *control, char *out) {
    const float *meta = reinterpret_cast<const float *>(
        getMcGameMetadata__FPQ29gt2k_menu17MemorycardControlPc(
            static_cast<MemorycardControl *>(control), out));
    if (meta) {
        int tenths = (int)(meta[7] * 10.0f);
        pdistd::sprintf(out, progressFormat, tenths / 10, tenths % 10);
    }
}

void getMcReplayCountText(MemorycardControl *ctrl, char *buf) {
    const McReplayMetaView *meta = reinterpret_cast<const McReplayMetaView *>(
        getMcReplayMetadata__FPQ29gt2k_menu17MemorycardControlPc(ctrl, buf));
    if (meta != 0) {
        formatResultTime(buf, meta->count);
    }
}

// Japan prints the lap word in English; the other releases translate it.
extern "C" void formatReplayLaps(void *control, char *out) {
    const int *meta = reinterpret_cast<const int *>(
        getMcReplayMetadata__FPQ29gt2k_menu17MemorycardControlPc(
            static_cast<MemorycardControl *>(control), out));
    if (meta) {
        int laps = meta[8];
#if !GT3_LOCALIZED_TEXT
        pdistd::sprintf(out, "%d Laps", laps);
#else
        pdistd::sprintf(out, "%d", laps);
        strcat(out, laps < 2 ? MemoryCardTranslations[7] : MemoryCardTranslations[8]);
#endif
    }
}

extern const char g_mcTrackSep[] = " ";

static inline void formatMcPower(char *buf, float power) {
#if !GT3_CONVERTED_UNITS
    pdistd::sprintf(buf, "%d PS", (int)power);
#else
    pdistd::sprintf(buf, "%d%s", (int)raceUnits.power(power), raceUnits.powerLabel());
#endif
}

void getMcReplayTrackName(MemorycardControl *ctrl, char *buf) {
    const McReplayMetaView *meta = reinterpret_cast<const McReplayMetaView *>(
        getMcReplayMetadata__FPQ29gt2k_menu17MemorycardControlPc(ctrl, buf));
    if (meta != 0) {
        strcpy(buf, getMcTrackPrefix(meta->trackKey));
        strcat(buf, g_mcTrackSep);
        strcat(buf, getMcTrackSuffix(meta->trackKey));
    }
}

extern "C" void copyReplayCourseName(MemorycardControl *control, char *out) {
    const MemorycardGT3File::Metadata *meta = getMcReplayMetadata__FPQ29gt2k_menu17MemorycardControlPc(control, out);
    if (meta) {
        RaceDataBase race;
        strcpy(out, raceCategoryDescription(race.view(), reinterpret_cast<const SavedReplaySummary *>(meta)->courseId));
    }
}

void getMcReplayPowerText(MemorycardControl *ctrl, char *buf) {
    const McReplayMetaView *meta = reinterpret_cast<const McReplayMetaView *>(
        getMcReplayMetadata__FPQ29gt2k_menu17MemorycardControlPc(ctrl, buf));
    if (meta != 0) {
        formatMcPower(buf, meta->power);
    }
}

void getMcBestlapValueText(MemorycardControl *ctrl, char *buf) {
    const McBestlapMetaView *meta = reinterpret_cast<const McBestlapMetaView *>(
        getMcBestlapMetadata__FPQ29gt2k_menu17MemorycardControlPc(ctrl, buf));
    if (meta != 0) {
        if (meta->mode == 17) {
            formatResultSpeed(buf, meta->value.speed);
        } else {
            formatResultTime(buf, meta->value.time);
        }
    }
}

void getMcBestlapTrackName(MemorycardControl *ctrl, char *buf) {
    const McBestlapMetaView *meta = reinterpret_cast<const McBestlapMetaView *>(
        getMcBestlapMetadata__FPQ29gt2k_menu17MemorycardControlPc(ctrl, buf));
    if (meta != 0) {
        strcpy(buf, getMcTrackPrefix(meta->trackKey));
        strcat(buf, g_mcTrackSep);
        strcat(buf, getMcTrackSuffix(meta->trackKey));
    }
}

extern "C" void copyBestlapCourseName(MemorycardControl *control, char *out) {
    const MemorycardGT3File::Metadata *meta = getMcBestlapMetadata__FPQ29gt2k_menu17MemorycardControlPc(control, out);
    if (meta) {
        RaceDataBase race;
        strcpy(out, raceCategoryDescription(race.view(), reinterpret_cast<const SavedGhostSummary *>(meta)->courseId));
    }
}

void getMcBestlapPowerText(MemorycardControl *ctrl, char *buf) {
    const McBestlapMetaView *meta = reinterpret_cast<const McBestlapMetaView *>(
        getMcBestlapMetadata__FPQ29gt2k_menu17MemorycardControlPc(ctrl, buf));
    if (meta != 0) {
        formatMcPower(buf, meta->power);
    }
}

void getMcBestlapWeightText(MemorycardControl *ctrl, char *buf) {
    const McBestlapMetaView *meta = reinterpret_cast<const McBestlapMetaView *>(
        getMcBestlapMetadata__FPQ29gt2k_menu17MemorycardControlPc(ctrl, buf));
    if (meta != 0) {
        int val = (int)meta->weight;
        pdistd::sprintf(buf, WEIGHT_FORMAT, val);
    }
}

void getMcSettingTrackName(MemorycardControl *ctrl, char *buf) {
    const McSettingMetaView *meta = reinterpret_cast<const McSettingMetaView *>(
        getMcSettingMetadata__FPQ29gt2k_menu17MemorycardControlPc(ctrl, buf));
    if (meta != 0) {
        strcpy(buf, getMcTrackPrefix(meta->trackKey));
        strcat(buf, g_mcTrackSep);
        strcat(buf, getMcTrackSuffix(meta->trackKey));
    }
}

extern "C" void copySettingCourseName(MemorycardControl *control, char *out) {
    const MemorycardGT3File::Metadata *meta = getMcSettingMetadata__FPQ29gt2k_menu17MemorycardControlPc(control, out);
    if (meta) {
        RaceDataBase race;
        strcpy(out, raceCategoryDescription(race.view(), reinterpret_cast<const SettingSummary *>(meta)->courseId));
    }
}

void getMcSettingPowerText(MemorycardControl *ctrl, char *buf) {
    const McSettingMetaView *meta = reinterpret_cast<const McSettingMetaView *>(
        getMcSettingMetadata__FPQ29gt2k_menu17MemorycardControlPc(ctrl, buf));
    if (meta != 0) {
        formatMcPower(buf, meta->power);
    }
}

// Free space is quoted without the two clusters a new save directory takes.
void formatCardFreeSpace(int port, void *, char *text, void *) {
    if (mcGetType(port) == 2) {
        if (mcGetFormatted(port)) {
            int free = mcGetFreeClusters(port) - 2;
            if (free < 0)
                free = 0;
            formatCreditsString(text, free);
            strcat(text, CARD_FREE_LABEL);
        } else {
            strcpy(text, CARD_UNFORMATTED_LABEL);
        }
    } else {
        text[0] = '\0';
    }
}

void formatFirstCardFreeSpace(void *control, void *text, void *context) {
    formatCardFreeSpace(0, control, static_cast<char *>(text), context);
}

void formatSecondCardFreeSpace(void *control, void *text, void *context) {
    formatCardFreeSpace(4, control, static_cast<char *>(text), context);
}

#if !GT3_LOCALIZED_TEXT
// Only the Japanese menu builds this prompt from a fixed string.
void formatInsertCardPrompt(void *, char *out) {
    enum { PS2Card = 2 };
    int first = mcGetType(0) == PS2Card;
    int second = mcGetType(4) == PS2Card;
    if (!first && !second)
        strcpy(out, "Please Insert Memory Card (8MB)");
    else
        *out = '\0';
}
#else
void clearSlotTitle(MemorycardControl *, char *text, int) {
    text[0] = 0;
}
#endif

extern "C" {

const MemorycardGT3File::Metadata *getMcGameMetadata__FPQ29gt2k_menu17MemorycardControlPc(
    MemorycardControl *control, char *out) {
    MemorycardFile *file = control->selectedFile();
    MemorycardGameFile *typed = dynamic_cast<MemorycardGameFile *>(file);
    if (typed && reinterpret_cast<FileStatusView *>(file)->ready())
        return typed->metadata();
    *out = 0;
    return 0;
}

const MemorycardGT3File::Metadata *getMcReplayMetadata__FPQ29gt2k_menu17MemorycardControlPc(
    MemorycardControl *control, char *out) {
    MemorycardFile *file = control->selectedFile();
    MemorycardReplayFile *typed = dynamic_cast<MemorycardReplayFile *>(file);
    if (typed && reinterpret_cast<FileStatusView *>(file)->ready())
        return typed->metadata();
    *out = 0;
    return 0;
}

const MemorycardGT3File::Metadata *getMcBestlapMetadata__FPQ29gt2k_menu17MemorycardControlPc(
    MemorycardControl *control, char *out) {
    MemorycardFile *file = control->selectedFile();
    MemorycardBestlapReplayFile *typed = dynamic_cast<MemorycardBestlapReplayFile *>(file);
    if (typed && reinterpret_cast<FileStatusView *>(file)->ready())
        return typed->metadata();
    *out = 0;
    return 0;
}

const MemorycardGT3File::Metadata *getMcSettingMetadata__FPQ29gt2k_menu17MemorycardControlPc(
    MemorycardControl *control, char *out) {
    MemorycardFile *file = control->selectedFile();
    MemorycardSettingFile *typed = dynamic_cast<MemorycardSettingFile *>(file);
    if (typed && reinterpret_cast<FileStatusView *>(file)->ready())
        return typed->metadata();
    *out = 0;
    return 0;
}

}

WidgetRecord cardPageRecords[51] = {
    WidgetRecord("b_pt_car", createCallbackText, getMcBestlapTrackName),
    WidgetRecord("b_pt_comment", createCallbackText, copySaveComment),
    WidgetRecord("b_pt_course", createCallbackText, copyBestlapCourseName),
    WidgetRecord("b_pt_date", createCallbackText, getMcModifiedDate),
    WidgetRecord("b_pt_mass", createCallbackText, getMcBestlapWeightText),
    WidgetRecord("b_pt_mode", createCallbackText, copySaveRaceCode),
    WidgetRecord("b_pt_power", createCallbackText, getMcBestlapPowerText),
    WidgetRecord("b_pt_size", createCallbackText, formatSelectedFileSize),
    WidgetRecord("b_pt_time", createCallbackText, getMcBestlapValueText),
    WidgetRecord("confirm_icon_face", createSingleIconView, 1),
    WidgetRecord("g_pt_cars", createCallbackText, getMcGameDaysText),
    WidgetRecord("g_pt_date", createCallbackText, getMcModifiedDate),
    WidgetRecord("g_pt_day", createCallbackText, getMcGameCompletionText),
    WidgetRecord("g_pt_g_achievement", createCallbackText, formatGameCompletion),
    WidgetRecord("g_pt_license", createCallbackText, copyGameLicense),
    WidgetRecord("g_pt_money", createCallbackText, getMcGameCreditsText),
    WidgetRecord("g_pt_size", createCallbackText, formatSelectedFileSize),
    WidgetRecord("icon_view_slot1", createIconView),
    WidgetRecord("icon_view_slot2", createIconView, 1),
    WidgetRecord("o_pt_copy_protect", createCallbackText, copySelectionLabel),
    WidgetRecord("o_pt_create", createCallbackText, getMcCreatedDate),
    WidgetRecord("o_pt_size", createCallbackText, formatSelectedFileSize),
    WidgetRecord("o_pt_title1", createCallbackText, copyTitleFirstLine),
    WidgetRecord("o_pt_title2", createCallbackText, selectedTitleSuffix),
    WidgetRecord("o_pt_update", createCallbackText, getMcModifiedDate),
    WidgetRecord("op_icon_face", createSingleIconView),
    WidgetRecord("progress_bar", createProgressBar),
    WidgetRecord("pt_free_slot1", createCallbackText, formatFirstCardFreeSpace),
    WidgetRecord("pt_free_slot2", createCallbackText, formatSecondCardFreeSpace),
    // The Japanese card page asks for a memory card here; the export releases leave the line empty.
    GT3_SELECT_LOCALIZED_RECORD(
        WidgetRecord("pt_message", createCallbackText, formatInsertCardPrompt),
        WidgetRecord("pt_message", createCallbackText, clearSlotTitle)),
    WidgetRecord("r_pt_car", createCallbackText, getMcReplayTrackName),
    WidgetRecord("r_pt_comment", createCallbackText, copySaveComment),
    WidgetRecord("r_pt_course", createCallbackText, copyReplayCourseName),
    WidgetRecord("r_pt_date", createCallbackText, getMcModifiedDate),
    WidgetRecord("r_pt_laps", createCallbackText, formatReplayLaps),
    WidgetRecord("r_pt_mode", createCallbackText, copySaveRaceCode),
    WidgetRecord("r_pt_power", createCallbackText, getMcReplayPowerText),
    WidgetRecord("r_pt_size", createCallbackText, formatSelectedFileSize),
    WidgetRecord("r_pt_time", createCallbackText, getMcReplayCountText),
    WidgetRecord("s_pt_car", createCallbackText, getMcSettingTrackName),
    WidgetRecord("s_pt_comment", createCallbackText, copySaveComment),
    WidgetRecord("s_pt_course", createCallbackText, copySettingCourseName),
    WidgetRecord("s_pt_date", createCallbackText, getMcModifiedDate),
    WidgetRecord("s_pt_mode", createCallbackText, copySaveRaceCode),
    WidgetRecord("s_pt_power", createCallbackText, getMcSettingPowerText),
    WidgetRecord("s_pt_size", createCallbackText, formatSelectedFileSize),
    WidgetRecord("text_box", createNameEntryTextBox),
    WidgetRecord("title_bar_slot1", createSlotTitle),
    WidgetRecord("title_bar_slot2", createSlotTitle, 1),
    WidgetRecord("title_base", createTitleView),
    WidgetRecord("working_icon_face", createSingleIconView, 2),
};

int cardPageRecordCount = sizeof(cardPageRecords) / sizeof(cardPageRecords[0]);

} // namespace gt2k_menu

#include "icon_view_deferred.h"
