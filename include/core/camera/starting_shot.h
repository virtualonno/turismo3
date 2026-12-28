#ifndef CORE_CAMERA_STARTING_SHOT_H
#define CORE_CAMERA_STARTING_SHOT_H

struct CameraPath;
struct CameraLapHistory;
struct ShotRace;

/* Resting view of the camera on the starting grid; angles are in radians. */
struct StartCameraPose {
    char poseHeader[64];
    float position[3];
    float yaw, pitch, roll;
};

struct StartingShot {
    char prefix[6];
    unsigned short flags;
    char shotHeader[56];
    float matrix[16];
    float scale, projectionPad, zoom;
    char projectionTail[68];
    float range;
    char rangeTail[8];
    int active;
    char activeTail[32];
    CameraPath *path;
    int pathTail;
    float progress;
};

extern "C" int updateStartingPath(StartingShot *view, ShotRace *race, void *input,
                                  StartCameraPose *pose, CameraLapHistory *laps);

#endif
