#ifndef CORE_SYSTEM_PORT_BASE_H
#define CORE_SYSTEM_PORT_BASE_H

#ifdef __GNUG__
#pragma interface
#endif

struct Control;

// A place a player's input comes from: a pad, a steering wheel, the two as one, or a linked console.
struct PortBase {
    int index;
    PortBase();
    virtual ~PortBase();
    virtual void poll(Control *) = 0;
    virtual void sample(Control *) = 0;
    virtual void setMotor(int, int) = 0;
    virtual void stopMotors() = 0;
    virtual int status() = 0;
    int getIndex() const { return index; }
    void setIndex(int value) { index = value; }
};

#endif
