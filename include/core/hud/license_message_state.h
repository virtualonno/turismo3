#ifndef CORE_HUD_LICENSE_MESSAGE_STATE_H
#define CORE_HUD_LICENSE_MESSAGE_STATE_H

struct LicenseRace;
class Surface;

// The message base class: a display overrides the steps it needs.
struct LicenseMessageState {
    unsigned char active;
    unsigned char complete;

    void stop();
    void start();
    void updateAward(LicenseRace *race);
    void updateFailure(LicenseRace *race);
    void advance();
    void drawAward(Surface *surface);
    void drawFailure(Surface *surface);
};

#endif
