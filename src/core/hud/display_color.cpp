#include "core/hud/display_color.h"

void DisplayColor::setChannel(int channel, float value, float maximum) {
    if (value < 0.0f) {
        channels[channel] = 0;
    } else if (value > maximum) {
        channels[channel] = static_cast<unsigned int>(maximum);
    } else {
        channels[channel] = static_cast<unsigned int>(value);
    }
}

// Scales each channel of a display colour.
DisplayColor scaleColor(const DisplayColor &base, float red, float green, float blue, float alpha) {
    DisplayColor result;
    if (red != 1.0f)
        result.setChannel(0, base.channels[0] * red, 255.0f);
    if (green != 1.0f)
        result.setChannel(1, base.channels[1] * green, 255.0f);
    if (blue != 1.0f)
        result.setChannel(2, base.channels[2] * blue, 255.0f);
    if (alpha != 1.0f)
        result.setChannel(3, base.channels[3] * alpha, 128.0f);
    return result;
}

// Offsets each channel of a display colour.
DisplayColor brightenColor(const DisplayColor &base, unsigned char red, unsigned char green,
                           unsigned char blue, unsigned char alpha) {
    DisplayColor result;
    if (red)
        result.setChannel(0, base.channels[0] + red, 255.0f);
    if (green)
        result.setChannel(1, base.channels[1] + green, 255.0f);
    if (blue)
        result.setChannel(2, base.channels[2] + blue, 255.0f);
    if (alpha)
        result.setChannel(3, base.channels[3] + alpha, 128.0f);
    return result;
}

// Channel access.
int DisplayColor::alpha() const { return channels[3]; }

int DisplayColor::blue() const { return channels[2]; }

int DisplayColor::green() const { return channels[1]; }

int DisplayColor::red() const { return channels[0]; }

void DisplayColor::setAlpha(unsigned int value) { channels[3] = value; }

void DisplayColor::setBlue(unsigned int value) { channels[2] = value; }

void DisplayColor::setGreen(unsigned int value) { channels[1] = value; }

void DisplayColor::setRed(unsigned int value) { channels[0] = value; }
