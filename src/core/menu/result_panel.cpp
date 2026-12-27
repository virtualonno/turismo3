#define GT3_RESULT_PANEL_OWNER
#include <new>
#include <string.h>
#include "core/graphics/pgl.h"
#include "core/graphics/vram.h"
#include "core/menu/menu_color.h"
#include "core/menu/object.h"
#include "core/menu/operator_base.h"
#include "core/menu/operator_list.h"
#include "core/race/race_menu_button.h"
#include "core/race/race_menu_page.h"
#include "core/race/pause_window_copies.h"
#include "core/system/pdistd_print_format.h"
#include "core/system/video_mode.h"
#include "core/system/virtual_slot.h"
#include "game/RaceMenuLayer.h"
#include "game/RaceMenuWindow.h"
#include "gt3/edition.h"
#include "core/race/pause_menu.h"
#include "core/system/unit_arena_64.h"
#include "core/menu/menu_vtable_slots.h"
#include "game/CarIconItem.h"
inline void CarIconItem::setIcon(ResultIcon *p) { icon = p; }
#include "game/ResultBar.h"
inline ResultBar::ResultBar() : previous(0), delay(0.0f) {}
inline ResultBar::~ResultBar() {}
inline void ResultBar::setDelay(float seconds) { delay = seconds; }
inline void ResultBar::setPrevious(RaceMenuWindow *window) { previous = window; }
#include "game/ResultTitleBar.h"
#include "game/ResultTermBar.h"
#include "game/ResultRankBar.h"
inline ResultRankBar::ResultRankBar() : rank(0), name(0), time(0), car(0) {
    rankText[0] = 0;
    valueText[0] = 0;
}

struct Surface;
struct RaceMenuPage;
extern void beginRaceMenu(Surface *surface);
extern void endRaceMenu();
extern void formatResultTime(char *out, int time);
extern void formatResultSpeed(char *out, float speed);
extern void setResultColor(const float *color, gt2k_menu::Item *item);
extern const char *RaceMenuTextTranslations[5];
extern void clipRaceMenu(float x, float y, float width, float height);
extern void resetRaceMenuClip();
extern void resetLayerItems(RaceMenuLayer *layer);

extern "C" {
void pglPushMatrix();
void pglPopMatrix();
void translateModel(float x, float y, float z);
void scaleModel(float sx, float sy, float sz);
void submitHudStrip(float *vertices, void *normals, void *colors, void *texCoords, int count);
float getGlobalX__CQ29gt2k_menu10Transitive(const void *node);
float getGlobalY__CQ29gt2k_menu10Transitive(const void *node);
void destroyRaceMenuLayerBase(void *layer, int flags) __asm__("_$_13RaceMenuLayer");
void destroyMenuItemBase(void *item, int flags) __asm__("_$_Q29gt2k_menu4Item");
void deleteMenuObjectPtr(void *ptr) __asm__("__dl__Q29gt2k_menu6ObjectPv");
}

namespace gt2k_menu {

int readResourceColor(MenuColor *out, const PageResources *res, const char *name, int index);

extern const float g_carIconQuadUv[] __attribute__((aligned(16))) = {
    0.0f, 0.0f, 1.0f, 0.0f,
    0.0f, 1.0f, 1.0f, 1.0f
};
extern const float g_carIconQuadPos[] = {
    -1.0f, -1.0f, 0.0f, 1.0f, -1.0f, 0.0f,
    -1.0f,  1.0f, 0.0f, 1.0f,  1.0f, 0.0f
};

struct CarIconTex {
    unsigned char pad00[0x2040];
    const void *pixels;
};

struct CarIconItemView {
    unsigned char pad00[0x38];
    float m_scaleX;
    float m_scaleY;
    unsigned char pad40[0xa4 - 0x40];
    float alpha;
    unsigned char padA8[0x100 - 0xa8];
    const CarIconTex *tex;
};

} // namespace gt2k_menu

struct ResultBarEvent {
    int type;
    int field04;
    int field08;
    int field0c;
    float field10;
    float field14;
    int field18;
    int field1c;
    int field20;
    int field24;
    int field28;
    int field2c;
};

struct RankAnchor {
    unsigned char pad00[0xac];
    int active;
};

struct ResultTitleBarState {
    RaceMenuWindow window;
    unsigned char padWindow[8];
    RankAnchor *anchors[3];
    void setMode(int mode);
};

struct ResultTermBarState {
    RaceMenuWindow window;
    void hide();
};

struct ResultRankBarState {
    RaceMenuWindow window;
    void clearRankBar();
};

struct ResultRankBarLoadState {
    RaceMenuWindow window;
    unsigned char pad34[8];
    gt2k_menu::Item *rankItem;
    gt2k_menu::Item *carNameItem;
    gt2k_menu::Item *timeItem;
    CarIconItem *carIcon;
    char rankText[16];

    void loadRankBar(RaceMenuPage *page, int rank);
};

struct ResultColor : gt2k_menu::MenuColor {
    ResultColor() : MenuColor(0.502f, 0.502f, 0.502f, 0.502f) {}
};

struct ResultWindowImpl {
    RaceMenuPageWave4 page;
    ResultTitleBar title;
    ResultTermBar term;
    ResultRankBar rows[7];
    ResultIcon *icons;
    int leaderTime, leaderLaps;
    int selected;
    ResultColor colors[2];
    int count;
    float elapsed;
    int mode, visible;
    float deadline;

    ResultWindowImpl() __asm__("__12ResultWindow");
    ~ResultWindowImpl() __asm__("_$_12ResultWindow");
    void open(int rowCount, int resultMode, float start) __asm__("open__12ResultWindowiif");
};

struct ResultPanel {
    unsigned char menu[444];
    ResultTitleBar title;
    ResultTermBar term;
    ResultRankBar rows[7];
    ResultIcon *icons;
    int leaderTime, leaderLaps;
    int selected;
    float highlight[4], normal[4];
    int count;
    float elapsed;
    int mode, visible;
    float deadline;

    void hide();
    int finished() const;
    void select(int);
    void update();
    void draw(Surface *);
    void exitAfter(float);

    void clearRows();
    void show();
    void setName(int, const char *, const char *);
    void setTime(int, int, int);
    void setLaps(int, int);
    void setSpeed(int, float);
    void setPoints(int, int);
    void setIcon(int, int);
};

struct ResultLayerObj {
    unsigned char pad00[0x2c];
    const VirtualSlot *vtable;
};

struct ResultBarOwnerView {
    unsigned char pad_0[256];
    unsigned int owner;
};

void showTitle(ResultTitleBar *bar, int mode) __asm__("setMode__19ResultTitleBarStatei");
void hideTerm(ResultTermBar *bar) __asm__("hide__18ResultTermBarState");
void clearRow(ResultRankBar *bar) __asm__("clearRankBar__18ResultRankBarState");
void loadRow(ResultRankBar *, RaceMenuPage *, int) __asm__("loadRankBar__22ResultRankBarLoadStateP12RaceMenuPagei");

static inline void enterAfter(ResultBar &bar, float seconds) { bar.delay = seconds; }
static inline void follow(ResultBar &bar, RaceMenuWindow *window) { bar.previous = window; }

extern const VirtualSlot raceMenuWindowDispatch[] __asm__("_vt$14RaceMenuWindow");

static inline void raceMenuLayerDtorThunk(ResultLayerObj *layer, int flags) {
    layer->vtable = raceMenuWindowDispatch;
    destroyRaceMenuLayerBase(layer, flags);
}

CarIconItem::CarIconItem(const char *name, const void *page)
    : gt2k_menu::Item(name, page), icon(0) {}

void CarIconItem::onDraw() {
    using namespace gt2k_menu;
    CarIconItemView *view = reinterpret_cast<CarIconItemView *>(this);
    if (!view->tex) {
        return;
    }
    gVramPool.uploadImage(0, 64, 32, view->tex->pixels);
    pglDisable(5);
    pglDisable(4);
    pglDisable(8);
    pglEnable(6);
    pglAlphaFunc(68, 1.0f);
    pglColor4f(1.0f, 1.0f, 1.0f, view->alpha);
    float gx = getGlobalX__CQ29gt2k_menu10Transitive(view);
    float gy = getGlobalY__CQ29gt2k_menu10Transitive(view);
    float hw = view->m_scaleX * 0.5f;
    float hh = view->m_scaleY * 0.5f;
    pglTexParameter(4, 2);
    pglTexParameter(5, 2);
    pglTexRegion(0, 0, 63);
    pglTexRegion(1, 0, 31);
#if GT3_TEX_CLAMP_LAST_TEXEL
    pglTexParameter(3, 0);
    pglTexParameter(2, 0);
#endif
    pglPushMatrix();
    translateModel(gx, gy, 0.0f);
    scaleModel(hw, hh, 1.0f);
    submitHudStrip(const_cast<float *>(g_carIconQuadPos), 0, 0, const_cast<float *>(g_carIconQuadUv), 4);
    pglPopMatrix();
}

void ResultBar::updateAfter(float elapsed) {
    if (elapsed > delay)
        update();
}

void ResultBar::drawAfter(float elapsed) {
    if (elapsed > delay)
        draw();
}

void ResultBar::update() {
    updateLayer();
    if (previous) {
        float prevHeight = previous->height();
        float ownHeight = height();
        float prevY = previous->y();
        float gap = y() - prevY;
        float target = (prevHeight + ownHeight) * 0.5f;
        if (gap < 0.0f)
            gap = 0.0f;
        gap += (target - gap) * 0.19f;
        setY(prevY + gap);
    }
}

void ResultBar::draw() {
    if (previous) {
        float prevHeight = previous->height();
        float ownHeight = height();
        float prevY = previous->y();
#if !GT3_DISPLAY_FIELD_HEIGHT_OFFSET
        float margin = 2.0f;
#else
        float margin = 512.0f;
#endif
        clipRaceMenu(0.0f, prevY + prevHeight * 0.5f, 640.0f, ownHeight + margin);
        drawLayer(0);
        resetRaceMenuClip();
    } else {
        drawLayer(0);
    }
}

extern const ResultBarEvent g_resultBarExitEvent[2] = {
    { 0x19, 0, 0, 0, -2.0f, 0.5f, 0, 0, 0, 0, 0, 1 },
    { 0x03, 0, 0, 0,  0.0f, 0.0f, 0, 0, 0, 0, 0, 1 },
};

void ResultBar::exitAfter(float) {
    broadcastEvent(const_cast<ResultBarEvent *>(g_resultBarExitEvent));
}

void ResultTitleBar::load(RaceMenuPage *page) {
    loadWindow(page, "result_title", 0);
    titles[0] = createItem(page, "b_title_result", 1);
    titles[1] = createItem(page, "b_title_point", 1);
    titles[2] = createItem(page, "b_title_total_point", 1);
    titles[0]->m_visible = 0;
    titles[1]->m_visible = 0;
    titles[2]->m_visible = 0;
    setAnchor(titles[0]);
}

extern const ResultBarEvent g_resultTitleHideEvent[3] = {
    { 0x18, 0, 0, 0, 0.0f, 0.0f, 0, 0, 0, 0, 0, 0 },
    { 0x19, 0, 0, 0, 2.0f, 0.5f, 0, 0, 0, 0, 0, 1 },
    { 0x03, 0, 0, 0, 0.0f, 0.0f, 0, 0, 0, 0, 0, 1 },
};

void ResultTitleBarState::setMode(int mode) {
    anchors[0]->active = 0;
    anchors[1]->active = 0;
    anchors[2]->active = 0;
    switch (mode) {
    case 0:
        window.setAnchor(reinterpret_cast<gt2k_menu::Transitive *>(anchors[0]));
        anchors[0]->active = 1;
        break;
    case 1:
        window.setAnchor(reinterpret_cast<gt2k_menu::Transitive *>(anchors[1]));
        anchors[1]->active = 1;
        break;
    case 2:
        window.setAnchor(reinterpret_cast<gt2k_menu::Transitive *>(anchors[2]));
        anchors[2]->active = 1;
        break;
    }
    resetLayerItems(&window);
    window.broadcastEvent(const_cast<ResultBarEvent *>(g_resultTitleHideEvent));
}

void ResultTermBar::load(RaceMenuPage *page) {
    loadWindow(page, "term_bar", "b_term");
}

extern const ResultBarEvent g_resultTermHideEvent[3] = {
    { 0x18, 0, 0, 0, 0.0f, 0.0f, 0, 0, 0, 0, 0, 0 },
    { 0x19, 0, 0, 0, 2.0f, 0.5f, 0, 0, 0, 0, 0, 1 },
    { 0x03, 0, 0, 0, 0.0f, 0.0f, 0, 0, 0, 0, 0, 1 },
};

void ResultTermBarState::hide() {
    window.setY(-1000.0f);
    resetLayerItems(&window);
    window.broadcastEvent(const_cast<ResultBarEvent *>(g_resultTermHideEvent));
}

void ResultRankBarLoadState::loadRankBar(RaceMenuPage *page, int rank) {
    window.loadWindow(page, "rank_bar", "b_bar");
    rankItem = window.createItem(page, "t_rank", 1);
    carNameItem = window.createItem(page, "t_car_name", 1);
    timeItem = window.createItem(page, "t_time", 1);
    carIcon = new CarIconItem("i_car_pict", page);
    window.attachItem(carIcon, 1);
    pdistd::sprintf(rankText, "%d", rank + 1);
    rankItem->setText(rankText);
}

extern const ResultBarEvent g_resultRankClearEvent[3] = {
    { 0x18, 0, 0, 0, 0.0f, 0.0f, 0, 0, 0, 0, 0, 0 },
    { 0x19, 0, 0, 0, 2.5f, 0.4f, 0, 0, 0, 0, 0, 1 },
    { 0x03, 0, 0, 0, 0.0f, 0.0f, 0, 0, 0, 0, 0, 1 },
};

void ResultRankBarState::clearRankBar() {
    window.setY(-1000.0f);
    resetLayerItems(&window);
    window.broadcastEvent(const_cast<ResultBarEvent *>(g_resultRankClearEvent));
    reinterpret_cast<ResultRankBar *>(this)->setName("", 0);
    reinterpret_cast<ResultRankBar *>(this)->setRunning();
}

void ResultRankBar::clear() {
    name->setText("");
    time->setText("");
}

void ResultRankBar::draw() {
    ResultBar::draw();
}

void ResultRankBar::update() {
    ResultBar::update();
}

void ResultRankBar::setName(const char *first, const char *second) {
    if (first) {
        strcpy(nameText, first);
        if (second) {
            strcat(nameText, " ");
            strcat(nameText, second);
        }
        name->setText(nameText);
    }
}

void ResultRankBar::setTime(int millis, int relative) {
    formatResultTime(valueText + 1, millis);
    valueText[0] = relative ? '+' : ' ';
    time->setText(valueText);
}

void ResultRankBar::setLaps(int laps, int relative) {
#if !GT3_LOCALIZED_TEXT
    pdistd::sprintf(valueText, "%c%d lap%c", relative ? '+' : ' ', laps, laps <= 1 ? ' ' : 's');
#else
    pdistd::sprintf(valueText, "%c%d", relative ? '+' : ' ', laps);
    strcat(valueText, laps < 2 ? RaceMenuTextTranslations[0] : RaceMenuTextTranslations[1]);
#endif
    time->setText(valueText);
}

void ResultRankBar::setPoints(int points, int relative) {
#if !GT3_LOCALIZED_TEXT
    pdistd::sprintf(valueText, "%c%d pt", relative ? '+' : ' ', points);
#else
    pdistd::sprintf(valueText, "%c%d", relative ? '+' : ' ', points);
    strcat(valueText, points < 2 ? RaceMenuTextTranslations[2] : RaceMenuTextTranslations[3]);
#endif
    time->setText(valueText);
}

void ResultRankBar::setSpeed(float speed) {
    formatResultSpeed(valueText, speed);
    time->setText(valueText);
}

void ResultRankBar::setRunning() {
#if !GT3_LOCALIZED_TEXT
    time->setText("Running...");
#else
    time->setText(RaceMenuTextTranslations[4]);
#endif
}

void ResultRankBar::clearTime() {
    time->setText("");
}

void ResultRankBar::setColor(const float *color) {
    setResultColor(color, name);
    setResultColor(color, time);
}

void ResultRankBar::setIcon(ResultIcon *icon) {
    car->icon = icon;
}

ResultWindowImpl::ResultWindowImpl() : icons(0), count(0), elapsed(0.0f), mode(0), visible(0), deadline(100000.0f) {
    page.loadPage("result1", "result");
    RaceMenuPage *resources = reinterpret_cast<RaceMenuPage *>(&page.resources);
    title.load(resources);
    for (int i = 0; i < 7; ++i)
        loadRow(&rows[i], resources, i);
    term.load(resources);
    gt2k_menu::readResourceColor(&colors[0], reinterpret_cast<gt2k_menu::PageResources *>(resources), "color_mine", 0);
    gt2k_menu::readResourceColor(&colors[1], reinterpret_cast<gt2k_menu::PageResources *>(resources), "color_others", 0);
}

ResultWindowImpl::~ResultWindowImpl() {
    title.resetLayer();
    term.resetLayer();
    for (int i = 0; i < 7; ++i)
        rows[i].resetLayer();
}

// Slides the title in first, then each row a moment later and the closing bar last.
void ResultWindowImpl::open(int rowCount, int resultMode, float start) {
    elapsed = 0.0f;
    enterAfter(title, start);
    count = rowCount;
    visible = 0;
    leaderTime = 0;
    leaderLaps = 0;
    selected = -1;
    mode = resultMode;
    showTitle(&title, resultMode);
    RaceMenuWindow *previous = &title;
    start += 1.0f;
    for (int i = 0; i < rowCount; ++i) {
        enterAfter(rows[i], start);
        follow(rows[i], previous);
        clearRow(&rows[i]);
        rows[i].setColor(&colors[1].r);
        previous = &rows[i];
        start += 0.12f;
    }
    enterAfter(term, start);
    follow(term, previous);
    hideTerm(&term);
    deadline = start + 1.0f;
}

void ResultPanel::clearRows() {
    for (int i = 0; i < 7; ++i)
        rows[i].clear();
}

void ResultPanel::show() {
    elapsed = 0.0f;
    visible = 1;
}

void ResultPanel::update() {
    if (visible) {
        elapsed += 1.0f / VideoFrameRate;
        title.updateAfter(elapsed);
        term.updateAfter(elapsed);
        for (int i = 0; i < count; ++i)
            rows[i].updateAfter(elapsed);
    }
}

void ResultPanel::hide() {
    visible = 0;
}

void ResultPanel::draw(Surface *surface) {
    if (visible) {
        beginRaceMenu(surface);
        title.drawAfter(elapsed);
        term.drawAfter(elapsed);
        for (int i = 0; i < count; ++i)
            rows[i].drawAfter(elapsed);
        endRaceMenu();
    }
}

void ResultPanel::exitAfter(float seconds) {
    if (visible) {
        title.exitAfter(seconds);
        term.exitAfter(seconds);
        for (int i = 0; i < count; ++i)
            rows[i].exitAfter(seconds);
        deadline = elapsed + seconds;
    }
}

void ResultPanel::setName(int row, const char *first, const char *second) {
    rows[row].setName(first, second);
}

void ResultPanel::setTime(int row, int millis, int laps) {
    if (mode == 0) {
        bool first = row == 0;
        if (first) {
            leaderTime = millis;
            leaderLaps = laps;
        }
        if (leaderLaps == laps)
            rows[row].setTime(first ? millis : millis - leaderTime, !first);
        else
            rows[row].setLaps(leaderLaps - laps, 1);
    }
}

void ResultPanel::setLaps(int row, int laps) {
    if (mode == 0) {
        if (row == 0)
            leaderLaps = laps;
        rows[row].setLaps(laps, 0);
    }
}

void ResultPanel::setSpeed(int row, float speed) {
    if (mode == 0)
        rows[row].setSpeed(speed);
}

void ResultPanel::setPoints(int row, int points) {
    if (mode == 1 || mode == 2)
        rows[row].setPoints(points, mode == 1);
}

void ResultPanel::setIcon(int row, int index) {
    if (icons)
        rows[row].setIcon(&icons[index]);
}

void ResultPanel::select(int row) {
    if (row != selected && row >= 0) {
        if (selected >= 0)
            rows[selected].setColor(normal);
        selected = row;
        rows[row].setColor(highlight);
    }
}

int ResultPanel::finished() const {
    return elapsed > deadline;
}
