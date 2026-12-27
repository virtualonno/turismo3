#ifndef CORE_HUD_DISPLAY_COLOR_H
#define CORE_HUD_DISPLAY_COLOR_H

// An RGBA display colour. Red, green and blue run to 255; alpha runs to 128, the GS value for opaque.
class DisplayColor {
public:
    unsigned char channels[4];

    DisplayColor() {}
    DisplayColor(unsigned int rgba) { setPacked(rgba); }
    DisplayColor(unsigned char red, unsigned char green, unsigned char blue, unsigned char alpha) {
        setRed(red);
        setGreen(green);
        setBlue(blue);
        setAlpha(alpha);
    }
    DisplayColor(const DisplayColor &other) {
        setRed(other.red());
        setGreen(other.green());
        setBlue(other.blue());
        setAlpha(other.alpha());
    }

    int red() const;
    int green() const;
    int blue() const;
    int alpha() const;
    void setRed(unsigned int value);
    void setGreen(unsigned int value);
    void setBlue(unsigned int value);
    void setAlpha(unsigned int value);
    void setChannel(int channel, float value, float maximum);
    void setPacked(unsigned int rgba);
    void setOpacity(float opacity) { setChannel(3, opacity * 128.0f, 128.0f); }
    void operator=(const DisplayColor &other) {
        channels[0] = other.channels[0];
        channels[1] = other.channels[1];
        channels[2] = other.channels[2];
        channels[3] = other.channels[3];
    }
    unsigned int packed() const {
        return (channels[0] | ((unsigned)channels[3] << 24)) |
               ((channels[2] << 16) | (channels[1] << 8));
    }
};

#endif
