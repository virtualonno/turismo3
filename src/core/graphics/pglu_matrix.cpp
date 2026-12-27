#include "ps2_hw.h"
#include "core/graphics/pgl_matrix.h"

void pgluNormalizeVec3(float *v, float x, float y, float z) {
    float scale = 1.0f;
    float length2 = x * x + y * y + z * z;
    EE_RSQRT_S_INPLACE(scale, length2);
    v[0] = x * scale;
    v[1] = y * scale;
    v[2] = z * scale;
}

void pgluCrossVec3(float *out, const float *a, const float *b) {
    out[0] = a[1] * b[2] - a[2] * b[1];
    out[1] = a[2] * b[0] - a[0] * b[2];
    out[2] = a[0] * b[1] - a[1] * b[0];
}

extern "C" {

/* Views the scene from the eye toward the center: the rows of the rotation are
   the viewer's side, true up and backward directions. */
void pglLookAt(float eyeX, float eyeY, float eyeZ, float centerX, float centerY, float centerZ,
               float upX, float upY, float upZ) {
    float matrix[16];
    float forward[3], up[3], trueUp[3], side[3];
    pgluNormalizeVec3(forward, centerX - eyeX, centerY - eyeY, centerZ - eyeZ);
    pgluNormalizeVec3(up, upX, upY, upZ);
    pgluCrossVec3(side, forward, up);
    pgluCrossVec3(trueUp, side, forward);
    matrix[0] = side[0];
    matrix[4] = side[1];
    matrix[8] = side[2];
    matrix[12] = 0.0f;
    matrix[1] = trueUp[0];
    matrix[5] = trueUp[1];
    matrix[9] = trueUp[2];
    matrix[13] = 0.0f;
    matrix[2] = -forward[0];
    matrix[6] = -forward[1];
    matrix[10] = -forward[2];
    matrix[14] = 0.0f;
    matrix[3] = 0.0f;
    matrix[7] = 0.0f;
    matrix[11] = 0.0f;
    matrix[15] = 1.0f;
    pglMultiplyMatrix(matrix);
    translateModel(-eyeX, -eyeY, -eyeZ);
}

/* Mirror subsequent geometry through the plane containing point. */
void pgluReflect(float x, float y, float z, float normalX, float normalY, float normalZ) {
    float matrix[16];
    float distance = x * normalX + y * normalY + z * normalZ;
    distance += distance;
    matrix[0] = 1.0f - 2.0f * normalX * normalX;
    matrix[1] = -2.0f * normalX * normalY;
    matrix[2] = -2.0f * normalX * normalZ;
    matrix[3] = 0.0f;
    matrix[4] = -2.0f * normalY * normalX;
    matrix[5] = 1.0f - 2.0f * normalY * normalY;
    matrix[6] = -2.0f * normalY * normalZ;
    matrix[7] = 0.0f;
    matrix[8] = -2.0f * normalZ * normalX;
    matrix[9] = -2.0f * normalZ * normalY;
    matrix[10] = 1.0f - 2.0f * normalZ * normalZ;
    matrix[11] = 0.0f;
    matrix[12] = distance * normalX;
    matrix[13] = distance * normalY;
    matrix[14] = distance * normalZ;
    matrix[15] = 1.0f;
    pglMultiplyMatrix(matrix);
}

void adjustModelProjection(float offset) {
    float matrix[16];
    pglStoreMatrix(matrix);
    float nearPlane = matrix[14] / (matrix[10] - 1.0f) + offset;
    float farPlane = matrix[14] / (matrix[10] + 1.0f) + offset;
    matrix[10] = -(farPlane + nearPlane) / (farPlane - nearPlane);
    matrix[14] = -2.0f * farPlane * nearPlane / (farPlane - nearPlane);
    pglLoadMatrix(matrix);
}
}
