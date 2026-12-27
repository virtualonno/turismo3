#include "core/race/loop_intervals.h"
#include "core/camera/shot_car.h"
#include "core/camera/shot_state.h"
#include "core/race/race_course.h"

struct CameraLap {
    int lap;
    float previous, current;
};

struct CameraLapHistory {
    int valid, samples;
    float length;
    CameraLap entries[7];
};

struct CameraSession {
    char header[24];
    ShotGrid *grid;
    char pad28[28];
    RaceCourse *course;
};

void resetCameraLaps(CameraLapHistory *history, CameraSession *session) {
    history->valid = 0;
    history->samples = 0;
    history->length = 1.0f;
    for (int j = 0; j < 7; ++j) {
        history->entries[j].previous = 0.0f;
        history->entries[j].current = 0.0f;
        history->entries[j].lap = 0;
    }
    if (!session) return;
    int span = session->course->cameraSpan();
    int count = session->grid->count;
    history->length = session->course->length();
    for (int i = 0; i < count; ++i) {
        MapCar *car = session->grid->cars[i]->car;
        int lap = car->lap;
        if (lap > 0) {
            lap = (lap - 1) % span;
        } else {
            lap = 0;
        }
        history->entries[i].lap = lap;
        history->entries[i].current = car->progress(0.0f);
    }
}

void advanceCameraLaps(CameraLapHistory *history, CameraSession *session) {
    int span = session->course->cameraSpan();
    int count = session->grid->count;
    for (int i = 0; i < count; ++i) {
        MapCar *car = session->grid->cars[i]->car;
        int lap = car->lap;
        if (lap > 0) lap = (lap - 1) % span;
        else lap = 0;
        history->entries[i].lap = lap;
        history->entries[i].previous = history->entries[i].current;
        history->entries[i].current = car->progress(0.0f);
    }
    if (++history->samples >= 2) history->valid = 1;
}

float LoopIntervals::span(int index) {
    if (!count)
        return 1.0f;
    float distance = intervals[index].end - intervals[index].start;
    if (distance > length / 3.0f)
        distance = -(length - distance);
    if (distance < -length / 3.0f)
        distance += length;
    return distance;
}
