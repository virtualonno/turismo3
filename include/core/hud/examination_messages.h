#ifndef CORE_HUD_EXAMINATION_MESSAGES_H
#define CORE_HUD_EXAMINATION_MESSAGES_H

#if defined(__GNUG__) && defined(GT3_LICENSE_PRIZE_OWNER)
#pragma interface "examination_messages.h"
#endif

#ifdef GT3_LICENSE_PRIZE_OWNER
struct DisplayColorDeferred {
    static void setRed(unsigned int param_0, unsigned int param_1) __asm__("setDisplayColorRed__FUiUi");
    static void setGreen(unsigned int param_0, unsigned int param_1) __asm__("setDisplayColorGreen__FUiUi");
    static void setBlue(unsigned int param_0, unsigned int param_1) __asm__("setDisplayColorBlue__FUiUi");
    static void setAlpha(unsigned int param_0, unsigned int param_1) __asm__("setDisplayColorAlpha__FUiUi");
    static void setPacked(unsigned int param_0, unsigned int rgba) __asm__("setPacked__12DisplayColorUi");
};

inline void DisplayColorDeferred::setRed(unsigned int param_0, unsigned int param_1) {
    *(unsigned char *)(unsigned char *)(unsigned int)param_0 = param_1;
}

inline void DisplayColorDeferred::setGreen(unsigned int param_0, unsigned int param_1) {
    *(unsigned char *)(unsigned char *)(param_0 + 1) = param_1;
}

inline void DisplayColorDeferred::setBlue(unsigned int param_0, unsigned int param_1) {
    *(unsigned char *)(unsigned char *)(param_0 + 2) = param_1;
}

inline void DisplayColorDeferred::setAlpha(unsigned int param_0, unsigned int param_1) {
    *(unsigned char *)(unsigned char *)(param_0 + 3) = param_1;
}

inline void DisplayColorDeferred::setPacked(unsigned int param_0, unsigned int rgba) {
    unsigned char *channels = (unsigned char *)param_0;
    channels[0] = rgba;
    channels[1] = rgba >> 8;
    channels[2] = rgba >> 16;
    channels[3] = rgba >> 24;
}
#endif

#include "core/hud/license_prize.h"
#include "core/hud/license_split_time.h"

#ifdef GT3_LICENSE_PRIZE_OWNER
class Surface;
struct LicenseRaceEvents;

extern "C" {
void __builtin_delete(void *);
extern const unsigned int examinationDispatchVt[] __asm__("_vt$20ExaminationDisplayer");
}

class ExaminationDisplayer {
protected:
    bool active : 8;
    unsigned char complete;

public:
    ExaminationDisplayer();
    ~ExaminationDisplayer();
    inline virtual void updateAward(LicenseRaceEvents *race) __asm__("examinationDisplayerUpdateAward") __attribute__((weak));
    inline virtual void updateFailure() __asm__("examinationDisplayerUpdateFailure") __attribute__((weak));
    inline virtual void advancePrize() __asm__("examinationDisplayerAdvancePrize") __attribute__((weak));
    inline virtual void drawAward(Surface *surface) __asm__("examinationDisplayerDrawAward") __attribute__((weak));
    inline virtual void drawFailure(Surface *surface) __asm__("examinationDisplayerDrawFailure") __attribute__((weak));
    inline virtual void destroy(int flags) __asm__("destroyExamination__FP13MessageHeaderi") __attribute__((weak));
    inline virtual void start() __asm__("start__20ExaminationDisplayer") __attribute__((weak));
    inline virtual void stop() __asm__("stop__20ExaminationDisplayer") __attribute__((weak));
};

inline void ExaminationDisplayer::updateAward(LicenseRaceEvents *) {}
inline void ExaminationDisplayer::updateFailure() {}
inline void ExaminationDisplayer::advancePrize() {}
inline void ExaminationDisplayer::drawAward(Surface *) {}
inline void ExaminationDisplayer::drawFailure(Surface *) {}
inline void ExaminationDisplayer::destroy(int flags) {
    *reinterpret_cast<const unsigned int **>(reinterpret_cast<char *>(this) + 4) = examinationDispatchVt;
    if (flags & 1) __builtin_delete(this);
}
inline void ExaminationDisplayer::start() {
    active = 1;
    complete = 0;
}
inline void ExaminationDisplayer::stop() {
    active = 0;
}

#if defined(__GNUG__)
#pragma interface "examination_messages_inlines.h"
#endif
inline ExaminationDisplayer::ExaminationDisplayer() : active(0) {}
inline ExaminationDisplayer::~ExaminationDisplayer() {
    *reinterpret_cast<const unsigned int **>(reinterpret_cast<char *>(this) + 4) = examinationDispatchVt;
}
#if defined(__GNUG__)
#pragma interface "examination_messages.h"
#endif

class LicenseExaminationMessages : public ExaminationDisplayer {
    enum { PrizeCount = 3, PrizeBufferBytes = 0x32000 };
    int waitFrames;
    unsigned char phase;
    float background;
    float opacity;
    float prizeOpacity;
    int grade;
    const char *message;
    void *block;
    LicenseSplitTime split;
    LicensePrize prizes[PrizeCount];
    LicensePrize *current;
    unsigned char notify;

public:
    LicenseExaminationMessages();
    virtual void updateAward(LicenseRaceEvents *race) __asm__("updateAward__13LicenseResultP17LicenseRaceEvents");
    virtual void updateFailure() __asm__("updateFailure__13LicenseResult");
    virtual void advancePrize() __asm__("advanceLicensePrize__FPv");
    virtual void drawAward(Surface *surface) __asm__("drawAward__13LicenseResultP7Surface");
    virtual void drawFailure(Surface *surface) __asm__("drawFailure__13LicenseResultP7Surface");
    virtual void destroy(int flags) __asm__("destroyLicensePanel");
    virtual void stop() __asm__("hideLicenseExamMessage__FP18LicenseExamMessage");
    virtual void startExam(int grade, void *time, unsigned char notify, void *message, void *index)
        __asm__("start__18LicenseExamMessageiPvUcT2T2");
    int currentPhase() const;
    void advancePhase();
    void setPhase(int value);
};
#else
class ExaminationDisplayer {
protected:
    bool active : 8;
    unsigned char complete;

public:
    ExaminationDisplayer() : active(0) {}
#ifdef GT3_EMIT_EXAMINATION_DISPLAYER_RTTI
    virtual void initialize() {}
    virtual void update() {}
    virtual void finish() {}
    virtual void clear() {}
    virtual void draw(void *context) {}
    virtual ~ExaminationDisplayer() {}
    virtual void start() {}
    virtual void stop() {}
#else
    virtual void initialize();
    virtual void update();
    virtual void finish();
    virtual void clear();
    virtual void draw(void *context);
    virtual ~ExaminationDisplayer() {}
    virtual void start();
    virtual void stop();
#endif
    void hide() { active = false; }
};

class TimeTrialExaminationMessages : public ExaminationDisplayer {
    int waitFrames;
    unsigned char phase;
    float elapsed;
    float opacity;
    int result;

public:
    TimeTrialExaminationMessages();
    virtual void update();
    virtual ~TimeTrialExaminationMessages();
    void begin(int event, int value);
    int currentPhase() const;
    void advancePhase();
    void setPhase(int value);
};

class LicenseExaminationMessages : public ExaminationDisplayer {
    enum { PrizeCount = 3, PrizeBufferBytes = 0x32000 };
    int waitFrames;
    unsigned char phase;
    float background;
    float opacity;
    float prizeOpacity;
    int grade;
    const char *message;
    void *block;
    LicenseSplitTime split;
    LicensePrize prizes[PrizeCount];
    LicensePrize *current;
    unsigned char notify;

public:
    LicenseExaminationMessages();
    virtual void update();
    virtual ~LicenseExaminationMessages();
    int currentPhase() const;
    void advancePhase();
    void setPhase(int value);
};
#endif

#endif
