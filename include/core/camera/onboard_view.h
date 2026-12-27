#ifndef CORE_CAMERA_ONBOARD_VIEW_H
#define CORE_CAMERA_ONBOARD_VIEW_H

// Asks whether the on-board shot has to be abandoned for the race passed as target.
struct OnBoardView {
    int updateView(void *target);
    int updateMode(void *target);
};

#endif
