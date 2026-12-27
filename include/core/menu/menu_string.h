#ifndef GT3_CORE_MENU_MENU_STRING_H
#define GT3_CORE_MENU_MENU_STRING_H

#include "core/menu/object.h"

namespace gt2k_menu {

class String : public Transitive {
protected:
    char m_text[64];
    const char *m_fontName;
    int m_align;
    int m_splitChar;
    int m_length;

public:
    String(const char *text, const char *fontName);

    void setText(const char *text);
    virtual void onDraw();
    void setSplitChar(int splitChar);
    void setAlign(int align);
};

} // namespace gt2k_menu

#endif
