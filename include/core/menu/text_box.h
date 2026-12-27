#ifndef GT3_CORE_MENU_TEXT_BOX_H
#define GT3_CORE_MENU_TEXT_BOX_H

#if defined(__GNUG__) && defined(TEXT_BOX_OWNER)
#pragma interface
#endif

#ifdef TEXT_BOX_OWNER
extern "C" {
void __rtti_user(void *, const char *);
extern int textBoxSmartIndexType[2] __asm__("__tiQ29gt2k_menut11SmartIndexT1Zi");
}

static const char textBoxIndexName[] __asm__("textBoxIndexName") = "Q29gt2k_menut11SmartIndexT1Zi";

struct TextBoxDeferred {
    static void *indexType() __asm__("textBoxIndexType");
};

inline void *TextBoxDeferred::indexType() {
    if (!textBoxSmartIndexType[0])
        __rtti_user(textBoxSmartIndexType, textBoxIndexName);
    return textBoxSmartIndexType;
}
#endif

#include "core/menu/object.h"
#include "core/menu/page_resources.h"
#include "core/menu/smart_index.h"

class Control;

namespace gt2k_menu {

struct ItemDef;
struct ItemTextureArg;

// A line of text being typed. Each element holds one character, two bytes wide where the text needs it.
class TextBox : public Item {
    enum { Capacity = 128 };

    Control *m_control;
    Item m_cursorImage;
    int m_hasCursorImage;
    int m_characters[Capacity + 1];
    SmartIndexT<int> m_cursor;

public:
    TextBox(Control *control, const PageResources *resources, const ItemDef *def, const ItemTextureArg *texture);
    virtual ~TextBox();
    void insert(int character);
    virtual void onUpdate();
    void drawCursor();
    virtual void onDraw();
};

// The next text box starts with this text, takes this many characters and writes the result here.
void setTextBoxInput(const char *text);
void setTextBoxOutput(char *text);
void setMaxTextBoxLen(int length);

} // namespace gt2k_menu

#endif
