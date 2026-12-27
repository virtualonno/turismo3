#ifndef CORE_GRAPHICS_MODEL_RENDER_H
#define CORE_GRAPHICS_MODEL_RENDER_H

/* Shared model-rendering entry points.  Keeping these contracts in one header
   prevents model passes from silently drifting apart in their declarations. */
void updateModelPaletteBlends(unsigned int objectAddress);
void setPglMaterialTable(unsigned int table);
void setPglAlternateMaterials(unsigned int table);
void setPglAlternateTextures(unsigned int table);
void setPglTextureTable(unsigned int entries);
void applyStripState(int state);
void selectAlternateMaterial(int index);
void selectAlternateTexture(int index);

extern "C" {
void pgluSyncMatrix(void);
void pgluLoadProjectionMatrix(void);
void pgluLoadViewport(void);
void pgluLoadClipMatrix(void);
void pgluSetStripMode(int callback);
int pglGetRGB(void);
void pglFogColor(int color);
void pglProjectionScale(float scale);
void pglLoadMatrix(const float *matrix);
void pglRotate(float degrees, float x, float y, float z);
void pglBlendFixed(int func, int alpha);
void pglSetModelScale(int channel, const float *value);
void setModelFactor(int channel, float value);
void setReflectionTarget(float x, float y, float z);
void setHudWriteMask(unsigned int mask);
void setHudBlend(int mode);
void setModelDepthOffset(float offset);
void setModelBlendFactors(int func, int reference);
void setModelAlphaMode(int func, float reference);
void setModelBlendMode(int mode);
void setModelPointDepthOffset(float offset, float x, float y, float z);
float *allocateHudVertices(int count);
void drawModelStrip(float *vertices, void *normals, void *colors, void *texCoords, int count);
}

#endif
