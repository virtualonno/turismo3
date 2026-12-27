#define GT3_EMIT_SMART_INDEX_VTABLE
#include <string.h>
#include "core/menu/operator_base.h"
#include "core/menu/operator_list.h"
#include "core/graphics/font_display.h"
#include "core/graphics/pgl.h"
#include "core/menu/item_state.h"
#include "core/menu/text_box.h"
#include "core/system/control.h"

void playMenuSe(int soundId);
int fontGlyphBearingY(unsigned int font);
void drawLinkBackdrop(float x, float y, float width, float height);
unsigned int findPageItemResourceTexture(unsigned int param_0, unsigned int param_1);

namespace gt2k_menu {

TextBox *activeTextBox = 0;
int maxTextLength = 0;
const char *inputText = 0;
char *outputText = 0;

void insertCharacter(int *text, int capacity, int index, int character) {
    if (index < capacity) {
        playMenuSe(3);
        int i = capacity - 1;
        while (i > index) {
            text[i] = text[i - 1];
            --i;
        }
        text[i] = character;
    }
}

void removeCharacter(int *text, int capacity, int index) {
    if (index >= 0) {
        if (text[0]) {
            playMenuSe(3);
        }
        int i = index;
        for (; i < capacity - 1; ++i) {
            text[i] = text[i + 1];
        }
        text[i] = 0;
    }
}

int textLength(const int *text, int capacity) {
    int count = 0;
    while (count < capacity && text[count]) {
        ++count;
    }
    return count;
}

void encodeText(const int *text, char *out, int maxLength);
void decodeText(const char *in, int *text, int maxLength);

TextBox::TextBox(Control *control, const PageResources *resources, const ItemDef *def, const ItemTextureArg *texture)
    : Item(reinterpret_cast<int>(def), reinterpret_cast<int>(texture)),
      m_control(control),
      m_cursorImage(0, 0) {
    m_cursor.setRange(0, Capacity + 1);
    m_cursor.setValue(0);
    m_cursor.setClamp(ClampIndex);
    const ResourceChild *cursor = resources->hiddenChild("cursor");
    if (cursor) {
        const ItemTextureArg *image = reinterpret_cast<const ItemTextureArg *>(
            findPageItemResourceTexture(reinterpret_cast<unsigned int>(resources), reinterpret_cast<unsigned int>(cursor)));
        reinterpret_cast<ItemState *>(&m_cursorImage)->setResource(reinterpret_cast<const ItemDef *>(cursor), image);
        m_hasCursorImage = 1;
    } else {
        m_hasCursorImage = 0;
    }
    for (int i = 0; i < Capacity + 1; i++) {
        m_characters[i] = 0;
    }
    activeTextBox = this;
    if (maxTextLength > 0) {
        m_cursor.setRange(0, maxTextLength + 1);
    }
    if (inputText) {
        decodeText(inputText, m_characters, strlen(inputText));
        int length = 0;
        while (m_characters[length] != 0) {
            length++;
        }
        m_cursor.setValue(length);
    }
}

TextBox::~TextBox() {
    if (outputText) {
        encodeText(m_characters, outputText, maxTextLength);
    }
    inputText = 0;
    outputText = 0;
    maxTextLength = 0;
    activeTextBox = 0;
}

static inline int moveCursor(SmartIndexT<int> *cursor, int delta) {
    return cursor->move(delta);
}

void TextBox::insert(int character) {
    int limit = (maxTextLength > 0) ? maxTextLength : Capacity;
    if (textLength(m_characters, Capacity) < limit) {
        insertCharacter(m_characters, Capacity, m_cursor.rawValue(), character);
        moveCursor(&m_cursor, 1);
    }
}

void TextBox::onUpdate() {
    Item::onUpdate();
    if (m_control->pressed() & 0x80) {
        moveCursor(&m_cursor, -1);
        removeCharacter(m_characters, Capacity, m_cursor.rawValue());
        return;
    }
    if (m_control->repeat(0x10000, 30, 3)) {
        if (m_characters[m_cursor.rawValue()] && moveCursor(&m_cursor, 1)) {
            playMenuSe(3);
        }
    } else if (m_control->repeat(0x2000, 30, 3)) {
        if (moveCursor(&m_cursor, -1)) {
            playMenuSe(3);
        }
    }
}

void encodeText(const int *text, char *out, int maxLength) {
    int length = 0;
    for (int i = 0; i < maxLength && text[i] != 0; i++) {
        if (text[i] >= 256) {
            out[length++] = static_cast<char>(text[i] >> 8);
            out[length++] = static_cast<char>(static_cast<unsigned char>(text[i]));
        } else {
            out[length++] = static_cast<char>(static_cast<unsigned char>(text[i]));
        }
    }
    out[length] = 0;
}

void decodeText(const char *in, int *text, int maxLength) {
    int length = 0;
    for (int i = 0; i < maxLength && in[i] != 0; i++) {
        int character = in[i];
        if (character & 0x80) {
            text[length++] = ((character & 0xff) << 8) | static_cast<unsigned char>(in[i + 1]);
            i++;
        } else {
            text[length++] = character;
        }
    }
    text[length] = 0;
}

void TextBox::drawCursor() {
    char before[260];
    encodeText(m_characters, before, m_cursor.rawValue());
    float x = m_offsetX + displayWidth(&hudFontDisplay, before);
    float y = m_offsetY + static_cast<float>(fontGlyphBearingY(reinterpret_cast<unsigned int>(&hudFontDisplay))) * 0.5f;
    if (m_hasCursorImage) {
        m_cursorImage.m_posX.setPosition(x);
        m_cursorImage.m_posY.setPosition(y);
        m_cursorImage.Item::onDraw();
    } else {
        pglColor(0x80ffffffU);
        drawLinkBackdrop(x, y, 8.0f, 8.0f);
    }
}

void TextBox::onDraw() {
    ItemState *state = reinterpret_cast<ItemState *>(this);
    state->drawBody();
    if (m_def->flags & 4) {
        state->beginTextDraw();
        char text[260];
        encodeText(m_characters, text, Capacity);
        displayFormatted(&hudFontDisplay, "%s", text);
        state->endTextDraw();
    }
    drawCursor();
}

} // namespace gt2k_menu

gt2k_menu::TextBox *createNameEntryTextBox(void *control, const void *resources, int, const void *def) {
    using namespace gt2k_menu;
    const ItemTextureArg *texture = reinterpret_cast<const ItemTextureArg *>(
        findPageItemResourceTexture(reinterpret_cast<unsigned int>(resources), reinterpret_cast<unsigned int>(def)));
    TextBox *box = new TextBox(static_cast<Control *>(control), static_cast<const PageResources *>(resources),
                               static_cast<const ItemDef *>(def), texture);
    return box;
}

// Types the character on a key: the text of the key's item says which one.
void createNameEntryInputText(int, const char *name, int, const gt2k_menu::PageResources *resources) {
    using namespace gt2k_menu;
    ResourceChild *key = static_cast<ResourceChild *>(resources->findItem(name));
    if (key == 0) {
        return;
    }
    void *data = resources->childData(key);
    if (data == 0) {
        return;
    }
    const char *text = reinterpret_cast<const ItemTextDef *>(data)->text;
    int character = text[0];
    if (character == 0) {
        character = ' ';
    } else if (character & 0x80) {
        character = ((character & 0xff) << 8) | static_cast<unsigned char>(text[1]);
    }
    activeTextBox->insert(character);
}

namespace gt2k_menu {

void setMaxTextBoxLen(int length) {
    maxTextLength = length;
}

void setTextBoxOutput(char *text) {
    outputText = text;
}

void setTextBoxInput(const char *text) {
    inputText = text;
}

} // namespace gt2k_menu
