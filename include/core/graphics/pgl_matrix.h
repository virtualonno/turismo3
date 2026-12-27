#ifndef CORE_GRAPHICS_PGL_MATRIX_H
#define CORE_GRAPHICS_PGL_MATRIX_H

extern "C" {
void pglAspectRatio(float aspect);
void scaleModel(float, float, float);
void pglSetScale(float x, float y, float z);
void setCameraFrustum(float, float, float, float, float, float, float);
void pglMatrixMode(int mode);
void pglPushMatrix(void);
void pglPopMatrix(void);
void pglLoadIdentity(void);
void pglLoadMatrix(const float *matrix);
void pglStoreMatrix(float *);
void pglMultiplyMatrix(const float *);
void pglClearTranslation(void);
void pglClearRotation(void);
void pglRotateX(float);
void pglRotateZ(float);
void translateModel(float, float, float);
void pglInvertRigidMatrix(void);
/* Leaves the sine and cosine of an angle in degrees in vf1. */
void pglSinCosVector(float angle);
void projectParticle(float *out, const float *point);
/* Copies a matrix whose addresses may not be aligned. */
void copyMatrix(float *out, const float *matrix);
}
/* Sine and cosine of an angle in degrees. */
float pglSinDegrees(float angle);
float pglCosDegrees(float angle);
/* The angle of a direction in eighths of a turn. */
float atan2Eighths(float y, float x);
/* Sets a vector to a direction scaled to unit length. */
void pgluNormalizeVec3(float *out, float x, float y, float z);
/* Stores the cross product of two vectors. */
void pgluCrossVec3(float *out, const float *a, const float *b);

namespace gt2k_menu {
void setCameraParamFloat(float angle);
}

#endif
