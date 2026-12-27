#ifndef CORE_SYSTEM_CONTROL_H
#define CORE_SYSTEM_CONTROL_H

#ifdef __GNUG__
#pragma interface
#endif

#include "core/system/port_base.h"

struct ButtonState {
    unsigned mask;
    unsigned buttons;
    unsigned banks[2];
};

// One player's input for a frame, with the frame before it for the edges.
struct Control {
    int linked;
    Control *previous, *next;
    PortBase *port;
    int portIndex, mode;
    ButtonState last, current;
    int pressure[32];
    int repeating, frames;
    static int enabled;

    Control();
#ifdef GT3_EMIT_RACE_LINK_BATTLE_RTTI
    virtual void destroySlot(int flags);
#else
    virtual ~Control();
#endif
    void resetInput();
    void copyInput(const Control *source);
    void open(int index);
    void close();
    virtual void poll();
    virtual void sample();
    virtual int status();
    virtual unsigned buttons();
    virtual unsigned pressed();
    virtual unsigned released();
    virtual int analog(int axis);
    virtual void beginFrame();
    virtual void finishFrame();
    void attach(Control **head);
    void detach(Control **head);
    void setMotor(int motor, int value);
    void stopMotors();
    int repeat(unsigned mask, int delay, int interval);

    int isRepeating() const { return repeating != 0; }
    Control *getNext() const { return next; }
    void setPort(PortBase *p) { port = p; }
    void pollPort() { if (port) port->poll(this); }
    void samplePort() { if (port) port->sample(this); }
    void setPortIndex(int index) { portIndex = index; }
    void setMode(int value) { mode = value; }
    void setModeType(int type) { mode = type & 31; }
    void setModeGroup(int group) { mode = (group & 7) << 5; }
    void setBank(unsigned buttons, int bank) { current.banks[bank] = buttons; }
    void setButtons(unsigned buttons) { current.buttons = buttons; }
    void setPressure(int value, int button) { pressure[button] = value; }
    void copyPressure(const Control *source) {
        int *dst = pressure;
        const int *src = source->pressure;
        for (int i = 31; i != -1; --i)
            *dst++ = *src++;
    }
    int getPortIndex() const { return portIndex; }
    int getMode() const { return mode; }
    int modeType() const { return mode & 31; }
    int modeGroup() const { return mode >> 5 & 7; }
    unsigned getBank(int bank) const { return current.banks[bank]; }
    unsigned pressedBank(int bank) const {
        unsigned now = (current.banks[bank] & last.mask);
        unsigned before = (~last.banks[bank] & current.mask);
        return now & before;
    }
    unsigned releasedBank(int bank) const {
        unsigned now = (~current.banks[bank] & last.mask);
        unsigned before = (last.banks[bank] & current.mask);
        return now & before;
    }
    unsigned lastBank(int bank) const { return last.banks[bank]; }
    int getPressure(int button) const { return pressure[button]; }
    void ignoreEdges() { current.mask = 0; }
    void setEnabled(int value) { enabled = value; }
    int isEnabled() const { return enabled; }
    int isDown(unsigned mask) { return (buttons() & mask) != 0; }
    int isPressed(unsigned mask) { return (pressed() & mask) != 0; }
    int isReleased(unsigned mask) { return (released() & mask) != 0; }
};

#endif
