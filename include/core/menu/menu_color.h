#ifndef GT3_CORE_MENU_MENU_COLOR_H
#define GT3_CORE_MENU_MENU_COLOR_H

namespace gt2k_menu {

struct MenuColor {
    float r;
    float g;
    float b;
    float a;

    MenuColor() {}
    MenuColor(float cr, float cg, float cb, float ca) : r(cr), g(cg), b(cb), a(ca) {}
    MenuColor(unsigned int rgba) {
        r = static_cast<float>(static_cast<unsigned int>(rgba & 0xff)) / 255.0f;
        rgba >>= 8;
        g = static_cast<float>(static_cast<unsigned int>(rgba & 0xff)) / 255.0f;
        rgba >>= 8;
        b = static_cast<float>(static_cast<unsigned int>(rgba & 0xff)) / 255.0f;
        rgba >>= 8;
        a = static_cast<float>(static_cast<unsigned int>(rgba & 0xff)) / 255.0f;
    }

    void copyFrom(const MenuColor *src) {
        r = src->r;
        g = src->g;
        b = src->b;
        a = src->a;
    }

    unsigned int pack(float alpha) const;
};

} // namespace gt2k_menu

#endif
