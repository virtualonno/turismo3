#include <string.h>
#include "core/hud/instrument_text.h"
#include "core/menu/item_state.h"
#include "core/menu/menu_color.h"
#include "core/menu/menu_command.h"
#include "core/menu/menu_spring.h"
#include "core/menu/object.h"
#include "core/menu/page_resources.h"
#include "core/system/heap_operations.h"
#include "core/system/video_mode.h"
#include "core/system/virtual_slot.h"
#include "loader/inflate.h"
#include "core/menu/menu_vtable_slots.h"

extern void *currentMenuHeapAddress();
int fontGlyphBearingX(unsigned int font);
int selectDisplayFont(FontDisplay *display, const char *name);

extern "C" {
void relocateTexture__FPv(void *tex);
void placeDisplayText(FontDisplay *display, float x, float y);
float displayWidth(FontDisplay *display, const char *text);
void destroyTransitiveBase(void *obj, int flags) __asm__("_$_Q29gt2k_menu10Transitive");
void deleteItemObject(void *ptr) __asm__("__dl__Q29gt2k_menu6ObjectPv");
extern const struct ItemVtableBlock itemVtable __asm__("_vt$Q29gt2k_menu4Item");
int startTransitiveScript(void *item, const void *script);
void onDraw__Q29gt2k_menu9Rectangle(gt2k_menu::ItemState *item);
void drawMenuImage(gt2k_menu::ItemState *item);
void onDraw__Q29gt2k_menu8Drawable(gt2k_menu::ItemState *item);
void *menuImageTypeFn(void) __asm__("__tfQ29gt2k_menu5Image");
extern int __tiQ29gt2k_menu5Image[3];
}

extern const int defaultItemScript[24];

struct MenuItemTextLayoutView {
    unsigned char pad_0[240];
    unsigned int field_f0;
    float field_f4;
    float field_f8;
    unsigned int field_fc;
};

namespace gt2k_menu {

void restoreClip();
void clipBoxTop(float x, float w);

struct ItemDtorHost {
    unsigned char pad00[0x1c];
    const void *vtable;
    unsigned char pad20[0xcc - 0x20];
    int fieldCC;
    unsigned char padD0[0xe8 - 0xd0];
    void *bufA;
    void *bufB;
};

struct ItemTextRecord {
    unsigned short font;
    unsigned short flags;
    int reserved;
    const signed char *text;
};

struct ItemRecord {
    unsigned char header[64];
    unsigned int flags;
    unsigned char placement[36];
    const ItemTextRecord *text;
};

struct ItemTextFields {
    unsigned char image[216];
    float position;
    float speed;
    float width;
    const ItemRecord *record;
    unsigned char reserved[4];
    char *text;
};

struct SavedItemCornerColor : MenuColor {
    SavedItemCornerColor() : MenuColor(0.502f, 0.502f, 0.502f, 0.502f) {}
};

static inline ItemTextFields *textFields(Item *item) {
    return reinterpret_cast<ItemTextFields *>(item);
}

static signed char cornerOrder[4] = { 3, 2, 0, 1 };

extern const MenuCommand g_itemAlphaFadeParam[] = {
    { MenuCommand::Fade, { 0 }, 0, 0, { 2.5f, 0.4f }, 1 },
    { MenuCommand::Stop, { 0 }, 0, 0, { 0.0f }, 1 },
};

void initItemUv(ItemState *item, const ItemDef *def) {
    const ItemUvDef *uv = def->uv;
    if ((double)uv->u1 != 1.0 || (double)uv->v1 != 1.0) {
        item->uvMode = 2;
        item->uvWidth = uv->u1 - uv->u0;
        item->uvHeight = uv->v1 - uv->v0;
    }
}

void applyItemFlags(ItemState *item, const ItemDef *def) {
    if (def->flags & 0x80000) {
        item->styleFlags |= 3;
    }
}

void applyItemAlign(ItemState *item, const ItemDef *def) {
    switch (def->flags & 0xf0) {
    case 0:
        item->styleFlags |= 1;
        break;
    case 0x10:
        item->styleFlags |= 0x11;
        break;
    case 0x20:
        item->styleFlags |= 0x31;
        break;
    }
}

void initItemTransform(ItemState *item, const ItemDef *def) {
    item->order = def->order;
    float h = def->height;
    float w = def->width;
    float cy = 448.0f - (def->y + h * 0.5f);
    float cx = def->x + w * 0.5f;
    item->posX.setPosition(cx);
    item->posY.setPosition(cy);
    item->width = w;
    item->height = h;
}

void initItemColors(ItemState *state, const ItemDef *def) {
    if (def->flags & 2) {
        const unsigned char *red = def->colors;
        const unsigned char *green = def->colors + 1;
        const unsigned char *blue = def->colors + 2;
        const unsigned char *alpha = def->colors + 3;
        for (int i = 0; i < 4; ++i) {
            int index = cornerOrder[i];
            float scale = 1.0f;
            if (def->flags & 1)
                scale = 0.5f;
            int offset = index * 4;
            MenuColor &color = state->colors[i];
            color.r = red[offset] * (1.0f / 255.0f) * scale;
            color.g = green[offset] * (1.0f / 255.0f) * scale;
            color.b = blue[offset] * (1.0f / 255.0f) * scale;
            color.a = alpha[offset] * (1.0f / 255.0f) * 0.502f;
        }
    } else {
        state->setCorner(0, 0x80808080);
        state->setCorner(1, 0x80808080);
        state->setCorner(2, 0x80808080);
        state->setCorner(3, 0x80808080);
    }
}

void ItemAlphaView::startAlphaFade() {
    alpha = 0.0f;
    startTransitiveScript(this, g_itemAlphaFadeParam);
}

void ItemAlphaView::applyAlphaFlag(const ItemAlphaDef *def) {
    if (def->flags & 0xf00000) {
        startAlphaFade();
    } else {
        alpha = 1.0f;
    }
}

void ItemImageState::initImage(const ItemTextureArg *arg) {
    void *old = allocatedTexture;
    if (old) {
        allocatedTexture = 0;
        texture = 0;
        pdistdAllocatorFree(currentMenuHeapAddress(), old);
    }
    if (def->flags & 0x40000) {
        void *buf = pdistdAllocatorAllocate(currentMenuHeapAddress(), arg->decodedSize, 16);
        GZIP::InflateBase(static_cast<unsigned char *>(buf), static_cast<unsigned char *>(arg->source));
        relocateTexture__FPv(buf);
        allocatedTexture = buf;
        texture = buf;
    } else {
        texture = arg->source;
        allocatedTexture = 0;
    }
}

inline void Item::showItem() {
    if (m_def)
        reinterpret_cast<ItemAlphaView *>(this)->applyAlphaFlag(reinterpret_cast<const ItemAlphaDef *>(m_def));
    m_visible = 1;
}

Item::Item(int data, int arg)
    : m_def((const ItemDef *)data), m_allocatedTexture(0), m_text(0),
      m_color(0), m_offsetX(0), m_offsetY(0), m_disabled(0) {
    m_visible = 0;
    reinterpret_cast<ItemState *>(this)->setResource((const ItemDef *)data, (const ItemTextureArg *)arg);
    showItem();
}

Item::Item(const void *data, const void *resources)
    : m_def((const ItemDef *)data), m_allocatedTexture(0), m_text(0),
      m_color(0), m_offsetX(0), m_offsetY(0), m_disabled(0) {
    m_visible = 0;
    reinterpret_cast<ItemState *>(this)->setResource((const ItemDef *)data, findPageItemResourceTexture__FUiUi(resources, data));
    showItem();
}

Item::Item(const char *name, const void *resources)
    : m_def(0), m_allocatedTexture(0), m_text(0),
      m_color(0), m_offsetX(0), m_offsetY(0), m_disabled(0) {
    m_visible = 0;
    reinterpret_cast<ItemState *>(this)->setResourceByName(name, (const PageResources *)resources);
    showItem();
}

Item::Item(const char *name, void *resources, void *rect)
    : m_def(0), m_allocatedTexture(0), m_text(0),
      m_color(0), m_offsetX(0), m_offsetY(0), m_disabled(0) {
    m_visible = 0;
    reinterpret_cast<ItemState *>(this)->setResourceByName(name, (const PageResources *)resources);
    showItem();
    const ItemDef *layout = reinterpret_cast<const ItemDef *>(rect);
    float y = 448.0f - (layout->y + layout->height * 0.5f);
    float x = layout->x + layout->width * 0.5f;
    m_posX.setPosition(x);
    m_posY.setPosition(y);
}

} // namespace gt2k_menu

extern "C" void destroyItem(gt2k_menu::ItemDtorHost *item, int flags) __asm__("_$_Q29gt2k_menu4Item");
extern "C" void destroyItem(gt2k_menu::ItemDtorHost *item, int flags) {
    item->vtable = &itemVtable;
    if (item->bufA) {
        pdistdAllocatorFree(currentMenuHeapAddress(), item->bufA);
        item->bufA = 0;
        item->fieldCC = 0;
    }
    if (item->bufB) {
        pdistdAllocatorFree(currentMenuHeapAddress(), item->bufB);
        item->bufB = 0;
    }
    destroyTransitiveBase(item, 0);
    if (flags & 1) {
        deleteItemObject(item);
    }
}

namespace gt2k_menu {

void ItemState::setResource(const ItemDef *newDef, const ItemTextureArg *tex) {
    def = newDef;
    if (!newDef) {
        return;
    }
    if (newDef->flags & 1) {
        if (tex) {
            reinterpret_cast<ItemImageState *>(this)->initImage(tex);
        }
        initItemUv(this, def);
        applyItemFlags(this, def);
    }
    applyItemAlign(this, def);
    initItemTransform(this, def);
    initItemColors(this, def);
    if ((def->flags & 4) && def->textDef) {
        ItemTextDef *td = def->textDef;
        switch (td->flags & 0xf0) {
        case 0x10: {
            textPosition = 0.0f;
            textSpeed = width / (4.0f * VideoFrameRate);
            const char *font = td->fontName;
            if (!font || !*font || selectDisplayFont(&hudFontDisplay, font) < 0) {
                selectDisplayFont(&hudFontDisplay, "sw_16");
            }
            scaleDisplayText(&hudFontDisplay, 1.0f, 1.0f);
            textWidth = displayWidth(&hudFontDisplay, td->text);
            break;
        }
        case 0x20:
            textPosition = 0.0f;
            textSpeed = 1.0f;
            textWidth = 0.0f;
            break;
        default:
            textPosition = 0.0f;
            textSpeed = 0.0f;
            textWidth = 0.0f;
            break;
        }
    }
}

void ItemState::setResourceByName(const char *name, const PageResources *res) {
    const ItemDef *child = reinterpret_cast<const ItemDef *>(res->hiddenChild(name));
    if (child) {
        const ItemTextureArg *tex = findPageItemResourceTexture__FUiUi(res, child);
        setResource(child, tex);
    }
}

void Item::setText(const char *text) {
    char *old = textFields(this)->text;
    if (old) {
        textFields(this)->text = 0;
        pdistdAllocatorFree(currentMenuHeapAddress(), old);
    }
    if (text) {
        int length = strlen(text);
        char *copy = (char *)pdistdAllocatorAllocate(currentMenuHeapAddress(), length + 1, 16);
        strcpy(copy, text);
        textFields(this)->text = copy;
    }
}

void Item::onUpdate() {
    Transitive::onUpdate();
    ItemTextFields *fields = textFields(this);
    const ItemRecord *record = fields->record;
    if (record && (record->flags & 4)) {
        const ItemTextRecord *text = record->text;
        if (text) {
            switch (text->flags & 0xf0) {
            case 0x10:
                fields->position += fields->speed;
                if (fields->position > m_scaleX + fields->width) {
                    fields->position = 0.0f;
                }
                break;
            case 0x20:
                if (fields->position < 255.0f) {
                    const signed char *start = (const signed char *)fields->text;
                    fields->position += 1.0f;
                    if (!start) {
                        start = text->text;
                    }
                    if (start[(int)fields->position] & 0x80) {
                        fields->position += 1.0f;
                    }
                } else {
                    fields->position = 255.0f;
                }
                break;
            }
        }
    }
}

void ItemState::positionText(const ItemTextDef *textDef) {
    Transitive *item = reinterpret_cast<Transitive *>(this);
    float x[3], y[3];
    x[0] = item->getGlobalX() - item->m_scaleX * 0.5f + fontGlyphBearingX((unsigned int)&hudFontDisplay) * 0.5f;
    x[1] = item->getGlobalX();
    x[2] = item->getGlobalX() + item->m_scaleX * 0.5f - fontGlyphBearingX((unsigned int)&hudFontDisplay) * 0.5f;
    y[0] = item->getGlobalY() - item->m_scaleY * 0.5f;
    y[1] = item->getGlobalY();
    y[2] = item->getGlobalY() + item->m_scaleY * 0.5f;
    switch (textDef->flags & 15) {
    case 0: offsetX = x[0]; offsetY = y[0]; displayTextFlags(&hudFontDisplay, 4); break;
    case 1: offsetX = x[1]; offsetY = y[0]; displayTextFlags(&hudFontDisplay, 7); break;
    case 2: offsetX = x[2]; offsetY = y[0]; displayTextFlags(&hudFontDisplay, 6); break;
    case 3: offsetX = x[0]; offsetY = y[1]; displayTextFlags(&hudFontDisplay, 12); break;
    case 4: offsetX = x[1]; offsetY = y[1]; displayTextFlags(&hudFontDisplay, 15); break;
    case 5: offsetX = x[2]; offsetY = y[1]; displayTextFlags(&hudFontDisplay, 14); break;
    case 6: offsetX = x[0]; offsetY = y[2]; displayTextFlags(&hudFontDisplay, 8); break;
    case 7: offsetX = x[1]; offsetY = y[2]; displayTextFlags(&hudFontDisplay, 11); break;
    case 8: offsetX = x[2]; offsetY = y[2]; displayTextFlags(&hudFontDisplay, 10); break;
    }
    placeDisplayText(&hudFontDisplay, offsetX, offsetY);
}

void ItemState::beginTextDraw() {
    Transitive *item = reinterpret_cast<Transitive *>(this);
    const ItemTextDef *td = def->textDef;
    const char *font = td->fontName;
    if (!font || !*font || selectDisplayFont(&hudFontDisplay, font) < 0)
        selectDisplayFont(&hudFontDisplay, "sw_16");
    switch (td->flags & 0xf0) {
    case 0x10:
        clipBoxTop(item->getGlobalX(), item->m_scaleX);
        displayTextFlags(&hudFontDisplay, 12);
        placeDisplayText(&hudFontDisplay, item->getGlobalX() + item->m_scaleX * 0.5f - textPosition,
                         item->getGlobalY());
        break;
    case 0x20:
        positionText(td);
        break;
    default:
        positionText(td);
        break;
    }
    scaleDisplayText(&hudFontDisplay, 1.0f, 1.0f);
    MenuColor tint(color ? color : td->color);
    if (disabled) {
        tint.r *= 0.5f;
        tint.g *= 0.5f;
        tint.b *= 0.5f;
    }
    displayPackedColor(&hudFontDisplay, tint.pack(item->m_alpha));
}

void ItemState::endTextDraw() {
    if ((def->textDef->flags & 0xf0) == 0x10) restoreClip();
    displayTextFlags(&hudFontDisplay, 0);
}

void ItemState::drawBody() {
    int border = def->flags & 0xf00;
    if (border) switch (border) {
    case 0x100: borderMode = 3; borderWidth = 8.0f; break;
    case 0x200: borderMode = 1; borderWidth = 8.0f; break;
    case 0x300: borderMode = 2; borderWidth = 8.0f; break;
    }
    SavedItemCornerColor saved[4];
    if (disabled) {
        MenuColor *color = colors;
        MenuColor *backup = saved;
        for (int i = 3; i >= 0; --i) {
            backup->copyFrom(color);
            color->r *= 0.5f;
            color->g *= 0.5f;
            color->b *= 0.5f;
            ++color;
            ++backup;
        }
    }
    if ((def->flags & 1) && texture)
        drawMenuImage(this);
    else if (def->flags & 2)
        onDraw__Q29gt2k_menu9Rectangle(this);
    else
        onDraw__Q29gt2k_menu8Drawable(this);
    if (disabled) {
        for (int i = 0; i < 4; ++i)
            colors[i].copyFrom(&saved[i]);
    }
}

void Item::onDraw() {
    if (!m_def || !m_visible)
        return;
    ItemState *item = reinterpret_cast<ItemState *>(this);
    item->drawBody();
    if (m_def->flags & 4) {
        item->beginTextDraw();
        const char *text = m_text ? m_text : m_def->textDef->text;
        int length = strlen(text);
        char *buffer = (char *)__builtin_alloca(length + 1);
        strcpy(buffer, text);
        if ((m_def->textDef->flags & 0xf0) == 0x20) {
            int position = (int)m_textPosition;
            if (position < length)
                buffer[position] = 0;
        }
        displayFormatted(&hudFontDisplay, "%s", buffer);
        item->endTextDraw();
    }
}

int startItemScript(Item *item, const void *script) {
    const void *selected = 0;
    if (script) {
        selected = script;
    } else {
        const ItemRecord *record = textFields(item)->record;
        if (record && (record->flags & 0xf000000)) {
            selected = defaultItemScript;
        }
    }
    if (selected) {
        return startTransitiveScript(item, selected);
    }
    item->markDead();
}

} // namespace gt2k_menu

void menuItemSetFieldFc(unsigned int param_0, unsigned int param_1) {
    reinterpret_cast<MenuItemTextLayoutView *>(param_0)->field_fc = param_1;
    return;
}

void menuItemSetFieldF0(unsigned int param_0, unsigned int param_1) {
    reinterpret_cast<MenuItemTextLayoutView *>(param_0)->field_f0 = param_1;
    return;
}

float menuItemFieldF8(unsigned int param_0) {
    return reinterpret_cast<MenuItemTextLayoutView *>(param_0)->field_f8;
}

float menuItemFieldF4(unsigned int param_0) {
    return reinterpret_cast<MenuItemTextLayoutView *>(param_0)->field_f4;
}

struct ItemVtableBlock {
    VirtualSlot slots[9];
    unsigned int rttiText0[36];
    void *opBaseType;
    unsigned int opBaseFlags;
    void *opCellType;
    unsigned int opCellFlags;
    unsigned int rttiText1[20];
};

__asm__(".comm __tiQ29gt2k_menu4Item,12,8");

extern "C" {
extern int __tiQ29gt2k_menu4Item[3];

void *itemTypeFn(void) __asm__("__tfQ29gt2k_menu4Item");
void *itemTypeFn(void) {
    if (!__tiQ29gt2k_menu4Item[0]) {
        menuImageTypeFn();
        __rtti_si(__tiQ29gt2k_menu4Item, reinterpret_cast<const char *>(itemVtable.rttiText0), __tiQ29gt2k_menu5Image);
    }
    return __tiQ29gt2k_menu4Item;
}

extern int operatorBaseType[] __asm__("__tiQ29gt2k_menu8Operator");
extern int operatorCellTypeInfo[] __asm__("__tiQ29gt2k_menut4Cell1ZQ29gt2k_menu14OperatorHolder");

void slot___tfQ29gt2k_menu4Item() __asm__("__tfQ29gt2k_menu4Item");
void slot__$_Q29gt2k_menu4Item() __asm__("_$_Q29gt2k_menu4Item");
void slot_startItemScript__9gt2k_menuPQ29gt2k_menu4ItemPCv()
    __asm__("startItemScript__9gt2k_menuPQ29gt2k_menu4ItemPCv");
}

const int defaultItemScript[24] __attribute__((aligned(8))) = {
    0x00000019, 0x00000000, 0x00000000, 0x00000000,
    (int)0xc0d55555u, 0x3e19999a, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000001,
    0x00000006, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000001,
};

const ItemVtableBlock itemVtable __attribute__((aligned(8))) = {
    {
        { 0, 0, slot___tfQ29gt2k_menu4Item },
        { 0, 0, slot__$_Q29gt2k_menu4Item },
        { 0, 0, slot_onUpdate__Q29gt2k_menu4Item },
        { 0, 0, slot_onDraw__Q29gt2k_menu4Item },
        { 0, 0, slot_onEvent__Q29gt2k_menu6Object },
        { 0, 0, slot_startItemScript__9gt2k_menuPQ29gt2k_menu4ItemPCv },
        { 0, 0, slot_onScaleHook__Q29gt2k_menu5Image },
        { 0, 0, slot_onStartHook__Q29gt2k_menu10Transitive },
        { 0, 0, slot_onEndHook__Q29gt2k_menu10Transitive },
    },
    {
        0x67393251u, 0x5f6b3274u, 0x756e656du, 0x65744934u, 0x0000006du, 0x00000000u,
        0x67393251u, 0x5f6b3274u, 0x756e656du, 0x704f3231u, 0x74617265u, 0x694c726fu, 0x00007473u, 0x00000000u,
        0x67393251u, 0x5f6b3274u, 0x756e656du, 0x694c3474u, 0x5a317473u, 0x67393251u, 0x5f6b3274u,
        0x756e656du, 0x704f3431u, 0x74617265u, 0x6f48726fu, 0x7265646cu, 0x00000000u, 0x00000000u,
        0x67393251u, 0x5f6b3274u, 0x756e656du, 0x704f3431u, 0x74617265u, 0x6f48726fu, 0x7265646cu, 0x00000000u,
    },
    operatorBaseType, 0x40000000u,
    operatorCellTypeInfo, 0x40000028u,
    {
        0x67393251u, 0x5f6b3274u, 0x756e656du, 0x65433474u, 0x5a316c6cu, 0x67393251u, 0x5f6b3274u,
        0x756e656du, 0x704f3431u, 0x74617265u, 0x6f48726fu, 0x7265646cu, 0x00000000u, 0x00000000u,
        0x67393251u, 0x5f6b3274u, 0x756e656du, 0x65704f38u, 0x6f746172u, 0x00000072u,
    },
};
