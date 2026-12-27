#ifndef CORE_RACE_ORIENTATION_H
#define CORE_RACE_ORIENTATION_H

void carAxes(float *right, float *forward, float *up, float pitch, float roll, float heading);
float wrapAngle(float angle);
float angleDifference(float target, float current);
float blendAngles(float weightA, float a, float weightB, float b);

#endif
