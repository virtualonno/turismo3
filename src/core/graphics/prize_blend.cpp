/* The Japanese build blends the elements directly and has neither routine. */
#include "gt3/edition.h"
#if GT3_PRIZE_MATRIX_BLEND
#include "core/graphics/ee_math.h"
#include "core/graphics/prize_matrix.h"
#include "core/system/pdi_math.h"
#include <math.h>

/* The rotations of two matrices, without their scales. */
struct PrizeRotationBlend {
    float first[3][3], second[3][3];
    const PrizeMatrix &a, &b;

    static void normalize(float (*out)[3], const PrizeMatrix &source) {
        for (int i = 0; i < 3; ++i) {
            float length = 0.0f;
            for (int j = 0; j < 3; ++j) length += source.data[j * 4 + i] * source.data[j * 4 + i];
            length = EeMath::sqrt(length);
            if (length > 0.0f) {
                out[i][0] = source.data[i] / length;
                out[i][1] = source.data[4 + i] / length;
                out[i][2] = source.data[8 + i] / length;
            } else {
                out[i][0] = source.data[i];
                out[i][1] = source.data[4 + i];
                out[i][2] = source.data[8 + i];
            }
        }
    }

    PrizeRotationBlend(const PrizeMatrix &from, const PrizeMatrix &to) : a(from), b(to) {
        normalize(first, from);
        normalize(second, to);
    }
    int blend(PrizeMatrix *out, float wa, float wb);
};

/* The elements alone; PrizeMatrix also names them as words. */
struct PrizeMatrixValues { float data[16]; };

/* Turns the first rotation toward the second about the axis between them. */
int PrizeRotationBlend::blend(PrizeMatrix *out, float wa, float wb) {
    float weight = wa + wb;
    if (weight == 0.0f) return 0;
    weight = wa / weight;
    float turn[3][3];
    int i, j;
    for (i = 0; i < 3; ++i) {
        for (j = 0; j < 3; ++j) {
            turn[i][j] = 0.0f;
            for (int k = 0; k < 3; ++k) turn[i][j] += second[i][k] * first[j][k];
        }
    }
    float axis[3];
    axis[0] = turn[2][1] - turn[1][2];
    axis[1] = turn[0][2] - turn[2][0];
    axis[2] = turn[1][0] - turn[0][1];
    float length = (float)sqrt(axis[0] * axis[0] + axis[1] * axis[1] + axis[2] * axis[2]);
    if (length == 0.0f) return 0;
    for (int n = 0; n < 3; ++n) axis[n] /= length;
    // The trace gives the cosine of half the turn, the quaternion's scalar part.
    float cosine = EeMath::sqrt(turn[0][0] + turn[1][1] + turn[2][2] + 1.0f) * 0.5f;
    float angle;
    if (cosine <= -1.0f) angle = 3.1415927f;
    else if (cosine >= 1.0f) angle = 0.0f;
    else if (cosine == 0.0f) angle = 1.5707964f;
    else angle = sceneAtan2(EeMath::sqrt(1.0f - cosine * cosine), cosine);
    angle *= 1.0f - weight;
    float sine = raceCosine(angle);
    float x = axis[0] * sine, y = axis[1] * sine, z = axis[2] * sine;
    float w = raceSine(angle);
    turn[0][0] = 1.0f - 2.0f * (y * y + z * z);
    turn[0][1] = 2.0f * (x * y - z * w);
    turn[0][2] = 2.0f * (x * z + y * w);
    turn[1][0] = 2.0f * (x * y + z * w);
    turn[1][1] = 1.0f - 2.0f * (z * z + x * x);
    turn[1][2] = 2.0f * (y * z - w * x);
    turn[2][0] = 2.0f * (x * z - y * w);
    turn[2][1] = 2.0f * (y * z + w * x);
    turn[2][2] = 1.0f - 2.0f * (x * x + y * y);
    PrizeMatrixValues *target = (PrizeMatrixValues *)out;
    for (i = 0; i < 4; ++i) {
        for (j = 0; j < 4; ++j) {
            if (i == 3 || j == 3) {
                target->data[j * 4 + i] = a.data[j * 4 + i] * weight + b.data[j * 4 + i] * (1.0f - weight);
            } else {
                target->data[j * 4 + i] = 0.0f;
                for (int k = 0; k < 3; ++k) target->data[j * 4 + i] += turn[i][k] * a.data[j * 4 + k];
            }
        }
    }
    return 1;
}

void blendPrizeTransform(PrizeMatrix *out, float wa, const PrizeMatrix &a, float wb, const PrizeMatrix &b) {
    PrizeRotationBlend rotation(a, b);
    if (rotation.blend(out, wa, wb) != 1) out->blend(wa, a, wb, b);
}
#endif
