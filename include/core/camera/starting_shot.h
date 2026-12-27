#ifndef CORE_CAMERA_STARTING_SHOT_H
#define CORE_CAMERA_STARTING_SHOT_H

struct CameraPath;
struct CameraLapHistory;
struct ShotRace;

/* Resting view of the camera on the starting grid; angles are in radians. */
struct StartCameraPose {
    char pad00[64];
    float position[3];
    float yaw, pitch, roll;
};

struct StartingShot {
    char prefix[6];
    unsigned short flags;
    char pad08[56];
    float matrix[16];
    float scale, pad84, zoom;
    char pad8c[68];
    float range;
    char padd4[8];
    int active;
    char pade0[32];
    CameraPath *path;
    int pad104;
    float progress;
};

extern "C" int updateStartingPath(StartingShot *view, ShotRace *race, void *input,
                                  StartCameraPose *pose, CameraLapHistory *laps);

#endif
