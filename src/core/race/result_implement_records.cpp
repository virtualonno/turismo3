#include <new>
#include "core/graphics/font_display.h"
#include "core/hud/race_messages.h"
#include "core/race/race_entry.h"
#include "core/race/race_event_queue.h"
#include "core/system/control.h"
#include "core/system/video_mode.h"
#include "gt3/edition.h"
#include "core/menu/operator_base.h"
#include "core/system/unit_arena_64.h"
#include "core/race/race_camera_base.h"
#include "core/menu/operator_list.h"
#include "core/race/race_menu_button.h"
#include "core/race/pause_menu.h"
#include "core/race/result_bars.h"
#include "race_result.h"

static const float resultStep = 1.0f / VideoFrameRate;

extern "C" {
void finish__14RaceResultBase(void *);
void displayColor(FontDisplay *, float r, float g, float b, float a);
void forwardTextSpacing(FontDisplay *display, float character, float line);
void displayTextFlags(FontDisplay *, int flags);
}
int selectDisplayFont(FontDisplay *display, const char *name);
const char *formatRankOrdinal(int rank);
void formatResultTime(char *out, int time);

static inline void postResultDone(ResultContext *context) {
    reinterpret_cast<RaceEventQueue *>(reinterpret_cast<unsigned char *>(context) + 0x84)->post(1, 0, 0);
}

void ResultImplementRecords::initialize(ResultContext *context, int replay) {
    RaceResultBase::initialize(context, replay);
    recordsEnabled = !replay;
    initialDelay = 5.0f;
    displayDuration = 10.0f;
    rank = 0;
    displayState = 0;
}

void ResultImplementRecords::reset() {}

void ResultImplementRecords::finishResult(ResultContext *context) {
    if (recordsEnabled) {
        finish__14RaceResultBase(this);
        rank = computeRank(context);
    }
}

/* The rank holds for a moment, then leaves by itself or on the confirm button. */
void ResultImplementRecords::update(ResultContext *context, Control *control) {
    RaceResultBase::update(context, control);
    if (recordsEnabled && complete) {
        if (initialDelay > 0.0f) {
            initialDelay -= resultStep;
        } else {
            if ((control->pressed() & 0x40) || displayDuration < 0.0f)
                postResultDone(context);
            displayDuration -= resultStep;
        }
    }
}

void drawResultLabel(void *, const char *label, int x, int y, int dx, int dy,
                     unsigned color, unsigned shadow) {
    FontDisplay *display = &hudFontDisplay;
    displayPackedColor(display, shadow);
    placeDisplayTextInt(display, x + dx, y + dy);
    displayFormatted(display, label);
    displayPackedColor(display, color);
    placeDisplayTextInt(display, x, y);
    displayFormatted(display, label);
}

#if GT3_LOCALIZED_TEXT
const char *ResultImplementRecords::recordHeading() const {
    if (rank == 0)
        return RaceDisplayTranslations[RaceMessage::NewRecord];
    return RaceDisplayTranslations[RaceMessage::RecordTime];
}
#else
static const char *resultRankOrdinals[12] = {
    "1st", "2nd", "3rd", "4th", "5th", "6th",
    "7th", "8th", "9th", "10th", "11th", "12th"
};
#endif

// The Japanese build picks the rank and heading text here; the later builds ask
// formatRankOrdinal and the readout's own headingText.
void ResultImplementRecords::draw(Surface *, void *input) {
    if (!recordsEnabled || initialDelay > 0.0f)
        return;
    if ((unsigned)rank < 12) {
        displayTextFlags(&hudFontDisplay, 15);
        forwardTextSpacing(&hudFontDisplay, 4.0f, 0.0f);
        selectDisplayFont(&hudFontDisplay, "rank");
#if GT3_LOCALIZED_TEXT
        const char *label = formatRankOrdinal(rank + 1);
#else
        const char *label = resultRankOrdinals[rank];
#endif
        drawResultLabel(this, label, 320, 150, 3, 3, 0x801880d0, 0x80000000);
        forwardTextSpacing(&hudFontDisplay, 0.0f, 0.0f);
        displayState ^= 1;
        selectDisplayFont(&hudFontDisplay, "sw_20");
        placeDisplayTextInt(&hudFontDisplay, 320, 200);
        if (displayState)
            displayColor(&hudFontDisplay, 0.8f, 0.4f, 0.0f, 1.0f);
        else
            displayPackedColor(&hudFontDisplay, 0x80d0d0d0);
#if GT3_LOCALIZED_TEXT
        displayFormatted(&hudFontDisplay, recordHeading());
#else
        if (rank == 0)
            displayFormatted(&hudFontDisplay, "NEW RECORD");
        else
            displayFormatted(&hudFontDisplay, "RECORD TIME");
#endif
    }
    drawRecord(reinterpret_cast<ResultContext *>(input));
}

// The Japanese build has fixed English captions here and in drawMachineRecord; the
// later builds take them from label tables.
void ResultImplementRecords::drawRecord(ResultContext *context) {
    char text[64];
    formatResultTime(text, recordTime(context));
    displayTextFlags(&hudFontDisplay, 0);
    selectDisplayFont(&hudFontDisplay, "sw_16#1");
#if GT3_LOCALIZED_TEXT
    const char *label = RaceDisplayTranslations[RaceMessage::LapCountLabel];
#else
    const char *label = "Lap";
#endif
    drawResultLabel(this, label, 200, 270, 2, 2, 0x801880d0, 0x80000000);
    displayTextFlags(&hudFontDisplay, 2);
    selectDisplayFont(&hudFontDisplay, "sw_20#1*130,130");
    drawResultLabel(this, text, 440, 270, 2, 2, 0x801880d0, 0x80000000);
}

// The time a record screen shows and ranks: the car's total, unless the mode ranks something else.
unsigned int ResultImplementRecords::recordTime(const ResultContext *context) const {
    return reinterpret_cast<const RaceEntryCar *>(context->standings->cars[carIndex])->laps().totalTime;
}

// Unranked until a mode looks its time up in a record table.
int ResultImplementRecords::computeRank(ResultContext *) { return -1; }
