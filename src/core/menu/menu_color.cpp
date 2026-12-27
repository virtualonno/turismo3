#include "core/graphics/float_limits.h"
#include "core/menu/menu_color.h"
#include "core/menu/operator_base.h"
#include "core/menu/operator_list.h"

static inline int packChannel(float value) {
    float full = 1.0f;
    return (int)(minimum(maximum(value, 0.0f), full) * 255.0f);
}

struct HueColor {
    float hue, saturation, value, alpha;

    HueColor(const gt2k_menu::MenuColor &color);
};

namespace gt2k_menu {

unsigned int MenuColor::pack(float alpha) const {
    int red = packChannel(r);
    int green = packChannel(g);
    int blue = packChannel(b);
    int opacity = packChannel(a * alpha);
    return ((red & 255) | ((blue & 255) << 16)) | ((opacity << 24) | ((green & 255) << 8));
}

} // namespace gt2k_menu

void unpackMenuColor(gt2k_menu::MenuColor *color, unsigned packed) {
    color->r = (float)(packed & 0xff) / 255.0f;
    packed >>= 8;
    color->g = (float)(packed & 0xff) / 255.0f;
    packed >>= 8;
    color->b = (float)(packed & 0xff) / 255.0f;
    packed >>= 8;
    color->a = (float)(packed & 0xff) / 255.0f;
}

namespace gt2k_menu {

int compareMenuColors(const MenuColor &a, const MenuColor &b) {
    HueColor x(a), y(b);
    if (x.saturation > 0.1f && y.saturation > 0.1f) {
        int left = int(x.hue);
        int right = int(y.hue);
        left = (left + 15) / 30;
        right = (right + 15) / 30;
        if (left >= 12)
            left -= 12;
        if (right >= 12)
            right -= 12;
        float first = left, second = right;
        if (first != second) {
            if (first < second)
                return -1;
            return 1;
        }
    } else if (x.saturation > 0.1f || y.saturation > 0.1f) {
        if (x.saturation < y.saturation)
            return -1;
        if (x.saturation > y.saturation)
            return 1;
        return 0;
    }
    if (x.value < y.value)
        return -1;
    if (x.value > y.value)
        return 1;
    float diff = x.hue - y.hue;
    if (diff > 180.0f)
        diff -= 360.0f;
    if (diff < -180.0f)
        diff += 360.0f;
    if (diff < 0.0f)
        return -1;
    if (diff > 0.0f)
        return 1;
    return 0;
}

} // namespace gt2k_menu

HueColor::HueColor(const gt2k_menu::MenuColor &color) {
    float r = color.r;
    float g = color.g;
    float b = color.b;
    float a = color.a;
    float high = maximum(maximum(r, g), b);
    float range = high - minimum(minimum(r, g), b);
    value = high;
    saturation = high == 0.0f ? 0.0f : range / high;
    if (saturation == 0.0f) {
        hue = 0.0f;
    } else {
        if (r == high) {
            hue = (g - b) / range;
        } else if (g == high) {
            hue = (b - r) / range + 2.0f;
        } else if (b == high) {
            hue = (r - g) / range + 4.0f;
        }
        hue *= 60.0f;
        if (hue < 0.0f) {
            hue += 360.0f;
        }
    }
    alpha = a;
}
