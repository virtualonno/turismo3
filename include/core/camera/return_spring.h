#ifndef CORE_CAMERA_RETURN_SPRING_H
#define CORE_CAMERA_RETURN_SPRING_H

// Eases back to zero from wherever it was reset.
struct ReturnSpring {
    float value, velocity;

    void reset(float initial);
    float update();
};

#endif
