#ifndef CORE_CAMERA_SHOT_SELECTION_H
#define CORE_CAMERA_SHOT_SELECTION_H

struct CourseCamera;

struct ShotSample {
    unsigned char pad[52];
    unsigned short valid;
    float distance;
};

struct ShotSelection {
    struct Dispatch {
        char reserved[112];
        short adjust;
        int (*mode)(void *);
    } *dispatch;
    unsigned char pad04[252];
    int index;
    unsigned char pad104[5];
    unsigned char enabled;
    unsigned char pad10a[118];
    CourseCamera *range;
    unsigned char pad184[2260];
    short hasOverride, hasOffsets;
    float overrideValue, horizontalOffset, verticalOffset;
    unsigned char tracking[16];
    int mode, flags;
    short transition;
    unsigned char padA82[8];
    unsigned char disabled;

    void setOffsets(float horizontal, float vertical);
    void setOverride(float value);
    int inTransition() const;
    float weight();
    int selectedIndex();
    int evaluateMode();
    int resolvedMode();
    void updateShot(int car, int frame, int flags);
    int outside(int car, ShotSample *sample);
};

#endif
