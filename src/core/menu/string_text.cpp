#include <string.h>
#include "gt3/compiler.h"
#include "core/menu/operator_base.h"
#include "core/menu/operator_list.h"
#include "core/menu/menu_string.h"
#include "core/menu/menu_color.h"

struct FontDisplay;
extern FontDisplay hudFontDisplay;
int selectDisplayFont(FontDisplay *display, const char *name);

extern "C" {
void onDraw__Q29gt2k_menu8Drawable(gt2k_menu::Drawable *);
int fontGlyphBearingY__FUi(FontDisplay *);
void scaleDisplayText(FontDisplay *display, float x, float y);
void displayPackedColor(FontDisplay *, unsigned int);
void placeDisplayText(FontDisplay *display, float x, float y);
void displayTextFlags(FontDisplay *, int flags);
void displayFormatted(FontDisplay *display, const char *format, ...);
}

namespace gt2k_menu {

String::String(const char *text, const char *fontName)
    : Transitive(), m_fontName(fontName), m_align(0), m_splitChar(0) {
    strcpy(m_text, text);
    int len = strlen(text);
    m_length = len;
    m_charLimit = static_cast<float>(len);
}

void String::setText(const char *text) {
    strcpy(m_text, text);
}

void String::onDraw() {
    if (!m_visible)
        return;
    onDraw__Q29gt2k_menu8Drawable(this);
    if (m_fontName && *m_fontName)
        selectDisplayFont(&hudFontDisplay, m_fontName);
    else
        selectDisplayFont(&hudFontDisplay, "sw_16");
    float scale = 1.0f / fontGlyphBearingY__FUi(&hudFontDisplay);
    scaleDisplayText(&hudFontDisplay, m_scaleX * scale, m_scaleY * scale);
    displayPackedColor(&hudFontDisplay, reinterpret_cast<MenuColor *>(m_colors[0])->pack(m_alpha));
    float x = getGlobalX();
    float y = getGlobalY();
    placeDisplayText(&hudFontDisplay, x, y);
    char text[64];
    strcpy(text, m_text);
    if (int(m_charLimit) < int(strlen(text)))
        text[int(m_charLimit)] = 0;
    displayTextFlags(&hudFontDisplay, m_align);
    if (!m_splitChar) {
        displayFormatted(&hudFontDisplay, "%s", text);
    } else {
        int length = strlen(text);
        int i;
        for (i = 0; i < length; ++i)
            if (text[i] == m_splitChar)
                break;
        if (i != length) {
            text[i] = 0;
            displayFormatted(&hudFontDisplay, "%s", text);
            displayPackedColor(&hudFontDisplay, reinterpret_cast<MenuColor *>(m_colors[1])->pack(m_alpha));
            text[i] = m_splitChar;
            displayFormatted(&hudFontDisplay, text + i);
        } else {
            displayFormatted(&hudFontDisplay, "%s", text);
        }
    }
    displayTextFlags(&hudFontDisplay, 0);
    scaleDisplayText(&hudFontDisplay, 1.0f, 1.0f);
}

} // namespace gt2k_menu

struct MenuStringCursor {
    unsigned char reserved[264];
    unsigned int cursorIndex;
    unsigned int stringLength;
};

void resetMenuStringLength(unsigned int textObj, unsigned int length) {
    MenuStringCursor *cursor = reinterpret_cast<MenuStringCursor *>(textObj);
    cursor->stringLength = length;
    cursor->cursorIndex = 0;
    return;
}

void setMenuStringCursor(unsigned int textObj, unsigned int cursorIndex) {
    reinterpret_cast<MenuStringCursor *>(textObj)->cursorIndex = cursorIndex;
    return;
}
