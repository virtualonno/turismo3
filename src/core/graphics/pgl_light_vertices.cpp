#include "core/graphics/ee_math.h"
#include "core/graphics/pgl_packet.h"
#include "core/graphics/pgl_state.h"

/* Raises a cosine to an exponent in packed fixed-point form. */
float pglPowPackedExponent(int exponent, float base);

/* A light and a material may each carry a table of the falloff, indexed by the
   scaled cosine, in words the shared layout leaves unnamed or treats as flags. */
#define SPOT_TABLE(light) ((const float *)(light)->spotTable)
#define SPOT_TABLE_SCALE(light) ((light)->spotTableScale)
#define SHININESS_TABLE(material) ((const float *)(material)->shininessTable)
#define SHININESS_TABLE_SCALE(material) ((material)->shininessTableScale)

/* The light a vertex receives whatever the lights do. */
static inline void baseColor(const PglState *state, const PglMaterial *material,
                             float *red, float *green, float *blue, float *alpha) {
    *red = material->emission[0] + state->globalAmbient[0] * material->ambient[0];
    *green = material->emission[1] + state->globalAmbient[1] * material->ambient[1];
    *blue = material->emission[2] + state->globalAmbient[2] * material->ambient[2];
    *alpha = material->emission[3] + state->globalAmbient[3] * material->ambient[3];
}

static inline void loadVector(const float *vector, float *x, float *y, float *z) {
    *x = vector[0];
    *y = vector[1];
    *z = vector[2];
}

/* One byte of a packed color as a fraction of full intensity. */
#define COLOR_CHANNEL(color, shift) ((((color) >> (shift)) & 0xff) / 255.0f)

extern "C" {
/* Evaluates the lighting equation on the EE for each vertex of a strip and
   writes one packed color for each. */
void pglLightVertices(PglState *state, unsigned int *out, const float *vertices,
                      const float *normals, const unsigned int *colors, unsigned int count) {
    float scale = state->colorScale;
    PglMaterial *material = &state->materials[0];
    float baseRed, baseGreen, baseBlue, baseAlpha;
    baseColor(state, material, &baseRed, &baseGreen, &baseBlue, &baseAlpha);
    while (count-- > 0) {
        if (colors && state->colorMaterial) {
            pglApplyColorMaterial(state->colorFace, state->colorProperty, *colors);
            baseColor(state, material, &baseRed, &baseGreen, &baseBlue, &baseAlpha);
        }
        float red = baseRed, green = baseGreen, blue = baseBlue, alpha = baseAlpha;
        if (colors && !state->colorMaterial) {
            unsigned int color = *colors;
            red = baseRed + COLOR_CHANNEL(color, 0);
            green = baseGreen + COLOR_CHANNEL(color, 8);
            blue = baseBlue + COLOR_CHANNEL(color, 16);
            alpha = baseAlpha + COLOR_CHANNEL(color, 24);
        }
        float normalX, normalY, normalZ;
        loadVector(normals, &normalX, &normalY, &normalZ);
        for (PglLight *light = state->activeLights; light; light = (PglLight *)light->next) {
            float x, y, z, attenuation, spot, factor;
            if (light->modelPosition[3] == 0.0f) {
                x = light->modelPosition[0];
                y = light->modelPosition[1];
                z = light->modelPosition[2];
                attenuation = 1.0f;
                spot = 1.0f;
            } else {
                x = light->modelPosition[0] - vertices[0];
                y = light->modelPosition[1] - vertices[1];
                z = light->modelPosition[2] - vertices[2];
                float distance = EeMath::sqrt(x * x + y * y + z * z);
                if (distance > 0.0001f) {
                    float inverse = 1.0f / distance;
                    x *= inverse;
                    y *= inverse;
                    z *= inverse;
                }
                attenuation = 1.0f / (light->constant + distance * (light->exponent + distance * light->scale));
                if (light->cutoff == 180.0f) {
                    spot = 1.0f;
                } else {
                    float cosine = -x * light->direction[0] + -y * light->direction[1] + -z * light->direction[2];
                    if (cosine <= 0.0f || cosine < light->cosCutoff) {
                        spot = 0.0f;
                    } else if (SPOT_TABLE(light)) {
                        spot = SPOT_TABLE(light)[(int)(clamp(cosine, 0.0f, 1.0f) * SPOT_TABLE_SCALE(light))];
                    } else {
                        spot = pglPowPackedExponent(light->packedExponent, cosine);
                    }
                }
            }
            float ambientRed = material->ambient[0] * light->ambient[0];
            float ambientGreen = material->ambient[1] * light->ambient[1];
            float ambientBlue = material->ambient[2] * light->ambient[2];
            float incidence = normalX * x + normalY * y + normalZ * z;
            if (incidence <= 0.0f) {
                factor = attenuation * spot;
                red += factor * ambientRed;
                green += factor * ambientGreen;
                blue += factor * ambientBlue;
            } else {
                float diffuseRed = incidence * material->diffuse[0] * light->diffuse[0];
                float diffuseGreen = incidence * material->diffuse[1] * light->diffuse[1];
                float diffuseBlue = incidence * material->diffuse[2] * light->diffuse[2];
                float halfX, halfY, halfZ;
                /* The eye direction varies by vertex for a local viewer. */
                if (state->lightDirty & 0x40) {
                    halfX = vertices[0] - state->eyePosition[0];
                    halfY = vertices[1] - state->eyePosition[1];
                    halfZ = vertices[2] - state->eyePosition[2];
                    float distance = EeMath::sqrt(halfX * halfX + halfY * halfY + halfZ * halfZ);
                    if (distance > 0.0001f) {
                        float inverse = 1.0f / distance;
                        halfX *= inverse;
                        halfY *= inverse;
                        halfZ *= inverse;
                    }
                    halfX = x - halfX;
                    halfY = y - halfY;
                    halfZ = z - halfZ;
                } else {
                    halfX = x - state->eyeDirection[0];
                    halfY = y - state->eyeDirection[1];
                    halfZ = z - state->eyeDirection[2];
                }
                float highlight = normalX * halfX + normalY * halfY + normalZ * halfZ;
                float specularRed, specularGreen, specularBlue;
                if (highlight <= 0.0f) {
                    specularRed = 0.0f;
                    specularGreen = 0.0f;
                    specularBlue = 0.0f;
                } else {
                    highlight *= EeMath::rsqrt(1.0f, halfX * halfX + halfY * halfY + halfZ * halfZ);
                    highlight = minimum(highlight, 1.0f);
                    if (SHININESS_TABLE(material))
                        highlight = SHININESS_TABLE(material)[(int)(highlight * SHININESS_TABLE_SCALE(material) + 0.5f)];
                    else
                        highlight = pglPowPackedExponent(material->packedShininess, highlight);
                    specularRed = highlight * material->specular[0] * light->specular[0];
                    specularGreen = highlight * material->specular[1] * light->specular[1];
                    specularBlue = highlight * material->specular[2] * light->specular[2];
                }
                factor = attenuation * spot;
                red += factor * (ambientRed + diffuseRed + specularRed);
                green += factor * (ambientGreen + diffuseGreen + specularGreen);
                blue += factor * (ambientBlue + diffuseBlue + specularBlue);
            }
        }
        int packedRed = (int)clamp(red * scale, 0.0f, 255.0f);
        int packedGreen = (int)clamp(green * scale, 0.0f, 255.0f);
        int packedBlue = (int)clamp(blue * scale, 0.0f, 255.0f);
        int packedAlpha = (int)clamp(alpha * scale, 0.0f, scale);
        *out++ = packedAlpha << 24 | packedBlue << 16 | packedGreen << 8 | packedRed;
        vertices += 3;
        normals += 3;
        if (colors)
            ++colors;
    }
}
}
