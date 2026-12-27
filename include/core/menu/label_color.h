#ifndef GT3_CORE_MENU_LABEL_COLOR_H
#define GT3_CORE_MENU_LABEL_COLOR_H

namespace gt2k_menu {

// A text colour in floats, unpacked from the resource's packed 8-bit channels.
struct LabelColor {
    float red, green, blue, alpha;
    LabelColor &operator=(const LabelColor &src) {
        red = src.red;
        green = src.green;
        blue = src.blue;
        alpha = src.alpha;
        return *this;
    }
    LabelColor(unsigned rgba) {
        red = (rgba & 255) / 255.0f;
        rgba >>= 8;
        green = (rgba & 255) / 255.0f;
        rgba >>= 8;
        blue = (rgba & 255) / 255.0f;
        rgba >>= 8;
        alpha = (rgba & 255) / 255.0f;
    }
};

} // namespace gt2k_menu

#endif
