#include "core/menu/operator_base.h"
#include "core/menu/operator_list.h"
#include "core/menu/smart_index_double_range.h"
#include "core/garage/grouped_records.h"
#include "core/garage/record_data.h"
#include "core/menu/arcade_control.h"
#include "core/menu/arcade_item_owners.h"
#include "core/menu/label_color.h"
#include "core/menu/menu_command.h"
#include "core/menu/menu_string.h"
#include "core/menu/object.h"
#include "core/menu/page_layout.h"
#include "core/menu/page_manager.h"
#include "core/menu/page_resources.h"
#include "core/menu/scroll_arrows.h"
#include "core/menu/scroll_loop.h"
#include "core/menu/selection_cursor_host.h"
#include "core/menu/selection_widgets.h"
#include "core/menu/smart_index.h"
#include "gt3/edition.h"

extern "C" {
void *findPageItemResourceTexture__FUiUi(unsigned int a, unsigned int b);
int startTransitiveScript(void *obj, const void *anim);
}

#if !GT3_DUAL_MPEG_RPC
#define ARCADE_HDR_SHIFT (-0x20)
#else
#define ARCADE_HDR_SHIFT 0
#endif

// Speeds in pixels per second of the headers that slide in from the right.
#if GT3_PAL_VIDEO
static const float TrackHeaderSpeed = -2272.0f;
static const float ClassHeaderSpeed = -2000.0f;
#else
static const float TrackHeaderSpeed = -2304.0f;
static const float ClassHeaderSpeed = -2048.0f;
#endif

class TransitiveObj;

namespace gt2k_menu {
void finishTransition();
}

using gt2k_menu::MenuCommand;

// Set while the loop below pumps updates; the script's last step clears it.
int g_scrollLoopActive = 0;

extern "C" {
extern const MenuCommand g_scrollTargetAnim[] = {
    { MenuCommand::SetColor, { 0 }, 0, 0, { 0.0f, 0.0f, 0.0f, 1.0f }, 0 },
    { MenuCommand::FadeColor, { 0 }, 0, 0, { 0.0f, 0.0f, 0.0f, -4.0f, 0.25f }, 1 },
    { MenuCommand::SetBounds, { 0 }, 0, 0, { -10.0f, -10.0f }, 0 },
    { MenuCommand::Stop, { 0 }, 0, 0, { 0.0f }, 1 },
};

extern const MenuCommand g_scrollLoopAnim[] = {
    { MenuCommand::SetBounds, { 0 }, 0, 0, { 320.0f, 224.0f, 640.0f, 448.0f }, 0 },
    { MenuCommand::SetColor, { 0 }, 0, 0, { 0.0f }, 0 },
    { MenuCommand::FadeColor, { 0 }, 0, 0, { 0.0f, 0.0f, 0.0f, 4.0f, 0.25f }, 1 },
    { MenuCommand::Callback, { reinterpret_cast<int>(gt2k_menu::finishTransition) }, 0, 0, { 0.0f }, 0 },
    { MenuCommand::Stop, { 0 }, 0, 0, { 0.0f }, 1 },
};
}

extern const MenuCommand scrollFadeAnimationData[3]
    __asm__("_9gt2k_menu$scrollFadeAnimation");
const MenuCommand scrollFadeAnimationData[3] __attribute__((aligned(8))) = {
    { MenuCommand::Fade, { 0 }, 0, 0, { -4.0f, 0.25f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f }, 1 },
    { MenuCommand::SetAlpha, { 0 }, 0, 0, { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f }, 0 },
    { MenuCommand::Kill, { 0 }, 0, 0, { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f }, 1 },
};

extern "C" {
extern const MenuCommand g_arcadeModeHeaderInAnim[] = {
    { MenuCommand::Move, { 0 }, 0, 0, { -2560.0f, 0.0f, 0.25f }, 1 },
    { MenuCommand::Stop, { 0 }, 0, 0, { 0.0f }, 1 },
};

extern const MenuCommand g_arcadeModeHeaderOutAnim[] = {
    { MenuCommand::Move, { 0 }, 0, 0, { 2560.0f, 0.0f, 0.25f }, 1 },
    { MenuCommand::Kill, { 0 }, 0, 0, { 0.0f }, 1 },
};

extern const MenuCommand g_arcadeTrackHeaderInAnim[] = {
    { MenuCommand::Move, { 0 }, 0, 0, { TrackHeaderSpeed, 0.0f, 0.25f }, 1 },
    { MenuCommand::Stop, { 0 }, 0, 0, { 0.0f }, 1 },
};

extern const MenuCommand g_arcadeTrackHeaderOutAnim[] = {
    { MenuCommand::Move, { 0 }, 0, 0, { 2560.0f, 0.0f, 0.25f }, 1 },
    { MenuCommand::Kill, { 0 }, 0, 0, { 0.0f }, 1 },
};

extern const MenuCommand g_arcadeClassHeaderInAnim[] = {
    { MenuCommand::Move, { 0 }, 0, 0, { ClassHeaderSpeed, 0.0f, 0.25f }, 1 },
    { MenuCommand::Stop, { 0 }, 0, 0, { 0.0f }, 1 },
};

extern const MenuCommand g_arcadeClassHeaderOutAnim[] = {
    { MenuCommand::Move, { 0 }, 0, 0, { 2560.0f, 0.0f, 0.25f }, 1 },
    { MenuCommand::Kill, { 0 }, 0, 0, { 0.0f }, 1 },
};
}

namespace gt2k_menu {

extern const int scrollFadeAnimation[];

inline void translate(MenuSpring &spring, float delta) {
    spring.position += delta;
}

struct LabelStyle {
    int type;
    unsigned color;
    const char *text;
    const char *font;
};

struct LabelResource {
    char name[64];
    unsigned flags;
    float x, y, depth, width, height;
    char layout[16];
    LabelStyle *style;
};

static inline void setLabelColor(String *label, unsigned color) {
    *reinterpret_cast<LabelColor *>(label->m_colors[0]) = LabelColor(color);
    *reinterpret_cast<LabelColor *>(label->m_colors[1]) = LabelColor(color);
    *reinterpret_cast<LabelColor *>(label->m_colors[2]) = LabelColor(color);
    *reinterpret_cast<LabelColor *>(label->m_colors[3]) = LabelColor(color);
}

struct ModeHeaderIds {
    int ids[4];
};

struct SevenHeaderIds {
    int ids[7];
};

struct ArcadeHeaderOwner {
    unsigned char pad00[0x290];
    Object root;
    unsigned char pad2b0[0x4c0 - 0x290 - sizeof(Object)];
    unsigned int res;
    unsigned char pad4c4[0x38c0 - 0x4c4];
    int trackIndex;
    unsigned char pad38c4[0x38dc - 0x38c4];
    int classIndex;
    unsigned char pad38e0[0x3a30 + ARCADE_HDR_SHIFT - 0x38e0];
    int modeIndex;
    unsigned char pad3a34[0x3a54 - 0x3a34];
    Item *modeHeader;
    Item *trackHeader;
    Item *classHeader;
    ModeHeaderIds modeHeaderIds;
    int trackHeaderIds[6];
    SevenHeaderIds classHeaderIds;
};

struct ModeHeaderPair {
    int a;
    int b;
    int c;
    int d;
};

struct SevenHeaderCopy {
    int a, b, c, d, e, f, g;
};

} // namespace gt2k_menu

void ScrollLoopControl::animateScrollTarget() {
    startTransitiveScript(scrollTarget, g_scrollTargetAnim);
}

namespace gt2k_menu {

void finishTransition() {
    g_scrollLoopActive = 0;
}

} // namespace gt2k_menu

void ScrollLoopControl::runScrollLoop() {
    g_scrollLoopActive = 1;
    startTransitiveScript(scrollTarget, g_scrollLoopAnim);
    while (g_scrollLoopActive != 0) {
        tick();
    }
}

namespace gt2k_menu {

void TimeTrialDocOwner::createArrowPair(const ScrollRange &range, const void *arg, Object *parent) {
    arrowL = new Item("arrow_l", arg);
    reinterpret_cast<Object *>(arrowL)->attachTo(parent);
    arrowR = new Item("arrow_r", arg);
    reinterpret_cast<Object *>(arrowR)->attachTo(parent);
    reinterpret_cast<ScrollArrows *>(this)->update(range);
}

void ScrollArrows::update(const ScrollRange &range) {
    if (range.atStart())
        previous->visible = 0;
    else
        previous->visible = 1;
    if (range.atEnd())
        next->visible = 0;
    else
        next->visible = 1;
}

void ScrollArrows::clear() {
    previous = 0;
    next = 0;
}

void animateScroll(TransitiveObj *item) {
    startTransitiveScript(item, scrollFadeAnimation);
}

void ScrollArrows::attach(ScrollMotion &motion, ScrollTarget *target) {
    motion.target = target;
    motion.state = 3;
    translate(motion.x, -target->x);
    translate(motion.y, -target->y);
}

float pageOffset(int page) {
    return (pageGap + 448.0f) * page;
}

void showArcadeModeHeader(ArcadeHeaderOwner *owner) {
    int ids[4];
    ModeHeaderPair tmp;
    tmp.b = owner->modeHeaderIds.ids[1];
    tmp.a = owner->modeHeaderIds.ids[0];
    tmp.c = owner->modeHeaderIds.ids[2];
    tmp.d = owner->modeHeaderIds.ids[3];
    *reinterpret_cast<ModeHeaderPair *>(ids) = tmp;
    int id = ids[owner->modeIndex];
    void *data = 0;
    if (id != 0) {
        data = findPageItemResourceTexture__FUiUi(owner->res, static_cast<unsigned int>(id));
    }
    owner->modeHeader = new Item(id, reinterpret_cast<int>(data));
    startTransitiveScript(owner->modeHeader, g_arcadeModeHeaderInAnim);
    owner->modeHeader->attachTo(&owner->root);
    owner->modeHeader->m_alpha = 1.0f;
}

void hideArcadeModeHeader(ArcadeHeaderOwner *owner) {
    startTransitiveScript(owner->modeHeader, g_arcadeModeHeaderOutAnim);
    owner->modeHeader = 0;
}

void showArcadeTrackHeader(ArcadeHeaderOwner *owner) {
    int ids[7] = {
        owner->trackHeaderIds[0], owner->trackHeaderIds[1], owner->trackHeaderIds[2],
        owner->trackHeaderIds[3], owner->trackHeaderIds[4], owner->trackHeaderIds[5], 0
    };
    void *data = 0;
    GroupedRecords *records = reinterpret_cast<GroupedRecords *>(getCourseDatabase());
    int index = owner->trackIndex;
    const char *mode = reinterpret_cast<ArcadeControl *>(owner)->modeName();
    int id = ids[records->compactField6(index, reinterpret_cast<int>(mode))];
    if (id) data = findPageItemResourceTexture__FUiUi(owner->res, id);
    owner->trackHeader = new Item(id, reinterpret_cast<int>(data));
    startTransitiveScript(owner->trackHeader, g_arcadeTrackHeaderInAnim);
    owner->trackHeader->attachTo(&owner->root);
    owner->trackHeader->m_alpha = 1.0f;
}

void hideArcadeTrackHeader(ArcadeHeaderOwner *owner) {
    startTransitiveScript(owner->trackHeader, g_arcadeTrackHeaderOutAnim);
    owner->trackHeader = 0;
}

void showArcadeClassHeader(ArcadeHeaderOwner *owner) {
    int ids[7];
    SevenHeaderCopy tmp;
    tmp.b = owner->classHeaderIds.ids[1];
    tmp.a = owner->classHeaderIds.ids[0];
    tmp.c = owner->classHeaderIds.ids[2];
    tmp.d = owner->classHeaderIds.ids[3];
    tmp.e = owner->classHeaderIds.ids[4];
    tmp.f = owner->classHeaderIds.ids[5];
    tmp.g = owner->classHeaderIds.ids[6];
    *reinterpret_cast<SevenHeaderCopy *>(ids) = tmp;
    int id = ids[owner->classIndex];
    void *data = 0;
    if (id != 0) {
        data = findPageItemResourceTexture__FUiUi(owner->res, static_cast<unsigned int>(id));
    }
    owner->classHeader = new Item(id, reinterpret_cast<int>(data));
    startTransitiveScript(owner->classHeader, g_arcadeClassHeaderInAnim);
    reinterpret_cast<Object *>(owner->classHeader)->attachTo(&owner->root);
}

void hideArcadeClassHeader(ArcadeHeaderOwner *owner) {
    startTransitiveScript(owner->classHeader, g_arcadeClassHeaderOutAnim);
    owner->classHeader = 0;
}

MiniCursor *createTrialMiniCursor(SelectionCursorHost *host, const char *name, SmartIndexT<int> &index,
                                  MiniFormatter formatName, int flag) {
    const PageResources *res = *reinterpret_cast<const PageResources *const *>(reinterpret_cast<const char *>(host) + 0x4c0);
    const void *def = res->hiddenChild(name);
    if (!def) {
        return 0;
    }
    MiniCursor *cursor = new MiniCursor(reinterpret_cast<int>(def), &index);
    int count = index.m_max - index.m_min;
    for (int i = 0; i < count; ++i) {
        char buf[64];
        (host->*formatName)(buf, i, flag);
        const void *barDef = res->hiddenChild(buf);
        if (barDef) {
            cursor->setBar(i, barDef, res);
        }
    }
    return cursor;
}

} // namespace gt2k_menu

gt2k_menu::String *createArcadeSpecLabel(void *, const char *name, char *resources, float size) {
    using namespace gt2k_menu;
    LabelResource *res = reinterpret_cast<LabelResource *>(
        reinterpret_cast<PageResources *>(resources)->hiddenChild(name));
    String *label;
    if (res) {
        if ((res->flags & 4) && res->style && res->style->text) {
            if (res->style->font)
                label = new String(res->style->text, res->style->font);
            else
                label = new String(res->style->text, "sw_16");
        } else {
            label = new String("", "sw_16");
        }
        float y = 448.0f - (res->y + res->height * 0.5f);
        float x = res->x + res->width * 0.5f;
        label->m_posX.setPosition(x);
        label->m_posY.setPosition(y);
        label->m_scaleX = size;
        label->m_scaleY = size;
        if (res->style)
            setLabelColor(label, res->style->color);
        else
            setLabelColor(label, 0x80808080);
        reinterpret_cast<float *>(label)[6] = res->depth;
    } else {
        label = new String("", "sw_16");
    }
    return label;
}
