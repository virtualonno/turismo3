#define GT3_CAR_GET_MENU_CAMERA_OUT_OF_LINE
#ifdef __GNUG__
#pragma implementation "car_get_menu_camera.h"
#endif
#include "car_get_menu_camera.h"
#include "prize_orbit.h"
#include "prize_spinner.h"
#include "core/camera/showroom_camera.h"
#include "core/graphics/ee_math.h"
#include "core/graphics/pgl_matrix.h"
#include "core/graphics/pgl_state.h"
#include "core/graphics/vram.h"
#include "core/system/pdistd_random.h"
#include "core/system/video_mode.h"
#include "core/system/virtual_slot.h"
#include "core/system/rtti_runtime.h"

__asm__(".comm __tiQ29gt2k_menu16CarGetMenuCamera,12,8");

extern "C" {
void submitHudStrip(void *verts, void *normals, void *uvs, void *colors, int count);
void pglLookAt(float eyeX, float eyeY, float eyeZ, float centerX, float centerY, float centerZ,
               float upX, float upY, float upZ);
void updateOrbit__13MenuCarCamera(MenuCarCamera *, void *);
void destroyCameraBase() __asm__("_$_10CameraBase");
void *rtti_tf_MenuCarCamera() __asm__("__tf13MenuCarCamera");
extern int rtti_ti_MenuCarCamera[3] __asm__("__ti13MenuCarCamera");
void slot___tfQ29gt2k_menu16CarGetMenuCamera() __asm__("__tfQ29gt2k_menu16CarGetMenuCamera");
void slot_freeCameraBase__9gt2k_menuv() __asm__("freeCameraBase__9gt2k_menuv");
void slot_applyMenuCarProjection() __asm__("applyMenuCarProjection");
void slot_applyView__CQ29gt2k_menu16CarGetMenuCamera() __asm__("applyView__CQ29gt2k_menu16CarGetMenuCamera");
void slot_cameraBaseDefaultX__Fv() __asm__("cameraBaseDefaultX__Fv");
void slot_cameraBaseDefaultY() __asm__("cameraBaseDefaultY");
void slot_cameraBaseDefaultZ() __asm__("cameraBaseDefaultZ");
void slot_cameraBaseStoreProjectionMatrix() __asm__("cameraBaseStoreProjectionMatrix");
void slot_cameraBaseStoreViewMatrix() __asm__("cameraBaseStoreViewMatrix");
void slot_updateOrbit__13MenuCarCamera() __asm__("updateOrbit__13MenuCarCamera");
}

void sinCosDeg(float *sine, float *cosine, float angle);
extern char defaultControl[];

#define SPIN_TARGET CAR_GET_SPIN_TARGET
#define SPIN_STEP CAR_GET_SPIN_STEP
#define SPIN_FACTOR CAR_GET_SPIN_FACTOR

namespace gt2k_menu {

extern const VirtualSlot carGetMenuCameraDispatchSlots[] __asm__("_9gt2k_menu$carGetMenuCameraDispatch");

int prizeSlotAt(int position) {
    return position;
}

PrizeSpinner::PrizeSpinner(char count, char target)
    : position(0.0f), speed(0.0f), acceleration(0.0f),
      slotCount(count), targetSlot(target), state(Stopped) {}

void PrizeSpinner::startSpin() {
    state = Spinning;
    speed = 6.0f / VideoFrameRate;
}

// Brakes over the whole turns that fit in twelve slots, plus the way to the middle of the target.
void PrizeSpinner::startStop() {
    state = Stopping;
    float distance = targetSlot + 0.5f - position;
    while (distance < 0.0f)
        distance += slotCount;
    remaining = slotCount * (12 / slotCount) + distance;
    acceleration = -(speed * speed) / (2.0f * (remaining + 1.0f));
}

void PrizeSpinner::step() {
    switch (state) {
    case Stopped:
    case Spinning:
        break;
    case Stopping:
        speed += acceleration;
        remaining -= speed;
        // Keep creeping at one slot a second until the target comes round.
        if (speed <= 1.0f / VideoFrameRate)
            speed = 1.0f / VideoFrameRate;
        if (remaining <= 0.0f && slot() == targetSlot) {
            speed = 0.0f;
            state = Stopped;
        }
        break;
    }
    position += speed;
    while (position >= slotCount)
        position -= (int)(position / slotCount) * (float)slotCount;
}

void PrizeOrbit::initialize(const float *halfLengths, const float *widths) {
    int i;
    for (i = 0; i < count; ++i) {
        float spacing = (halfLengths[i] + halfLengths[(i + 1) % count]) * 1.1f;
        float breadth = widths[i] * 1.1f;
        if (i == 0) {
            diameter = spacing;
            width = breadth;
        } else {
            diameter = spacing < diameter ? diameter : spacing;
            width = breadth < width ? width : breadth;
        }
    }
    switch (count) {
    case 1: radius = 0.0f; break;
    case 2: radius = diameter * 0.5f; break;
    case 3: radius = diameter * 0.5773502691896257; break;
    case 4: radius = diameter * 0.707107f; break;
    }
    float previous = pdistd::randFloat() * 20.0f;
    for (i = 0; i < count; ++i) {
        angles[i] = pdistd::randFloat() * 20.0f + 80.0f + previous;
        while (angles[i] >= 360.0f) angles[i] -= 360.0f;
        previous = angles[i];
    }
    drag = -12.5f / VideoFrameRate;
    speed = 60.0f / VideoFrameRate;
    yaw = 0.0f;
}

void PrizeOrbit::update() {
    if (spinning != 0) {
        double target = SPIN_TARGET;
        if (target < 0.0) {
            target = -target;
        }
        double cur = speed;
        if (cur < 0.0) {
            cur = 0.0 - cur;
        }
        if (target < cur) {
            speed += -SPIN_STEP;
        } else {
            speed = SPIN_TARGET;
        }
        drag += SPIN_STEP;
        if (drag * SPIN_FACTOR < 0.0f) {
            drag = 0.0f;
        }
    }

    for (int i = 0; i < count; i++) {
        float *p = &angles[i];
        float s = speed;
        float v = *p + s;
        *p = v;
        if (v >= 360.0f) {
            *p = v - 360.0f;
        } else if (v < 0.0f) {
            *p = v + 360.0f;
        }
    }

    yaw += drag;
    if (yaw >= 360.0f) {
        yaw -= 360.0f;
    } else if (yaw < 0.0f) {
        yaw += 360.0f;
    }
}

void computeCameraOrbitOffset(const char *cam, int step, float *outX, float *outZ) {
    const PrizeOrbit *orbit = reinterpret_cast<const PrizeOrbit *>(cam);
    float s, c;
    float angle = (float)step * 360.0f / (float)orbit->count;
    sinCosDeg(&s, &c, angle);
    *outX = orbit->radius * c;
    *outZ = orbit->radius * s;
}

void computeCameraRotatedOffset(const char *cam, int step, float *outX, float *outZ) {
    const PrizeOrbit *orbit = reinterpret_cast<const PrizeOrbit *>(cam);
    float ox, oz;
    float s, c;
    computeCameraOrbitOffset(cam, step, &ox, &oz);
    sinCosDeg(&s, &c, orbit->yaw);
    *outX = ox * c + oz * s;
    *outZ = -ox * s + oz * c;
}

void applyCameraFloat(const float *ptr) {
    setCameraParamFloat(*ptr);
}

struct CameraOrbitState {
    float x;
    float y;
    float params[4];

    void applyStep(int index);
};

void CameraOrbitState::applyStep(int index) {
    float ox;
    float oz;
    computeCameraOrbitOffset((const char *)this, index, &ox, &oz);
    translateModel(ox, 0.0f, oz);
    setCameraParamFloat(params[index]);
}

} // namespace gt2k_menu

struct HudVertex {
    float x;
    float y;
    float z;
};

static inline float exactAbs(float value) {
    __asm__ volatile("abs.s %0, %1" : "=f"(value) : "f"(value));
    return value;
}

/* Draws a ring sector between the unit circle and radius. Each strip spans at
   most 120 degrees, so wider sectors are halved. */
void drawHudRingSector(float start, float end, float radius) {
    float sweep = end - start;
    if (exactAbs(sweep) > 120.0f) {
        float middle = (start + end) * 0.5f;
        drawHudRingSector(start, middle, radius);
        drawHudRingSector(middle, end, radius);
        return;
    }
    HudVertex *verts = reinterpret_cast<HudVertex *>(allocateHudVertices(24));
    float angle = start;
    float step = sweep / 15.0f;
    for (int i = 0; i < 32; i += 2) {
        HudVertex *v = &verts[i];
        float s, c;
        sinCosDeg(&s, &c, angle);
        v[0].x = c;
        v[0].y = 0.0f;
        v[0].z = s;
        v[1].x = c * radius;
        v[1].y = 0.0f;
        v[1].z = s * radius;
        angle += step;
    }
    submitHudStrip(verts, 0, 0, 0, 32);
}

void drawHudRingQuadrants(unsigned int colorA, unsigned int colorB, float radius) {
    for (int q = 0; q < 4; q++) {
        float angle = q * 90.0f;
        HudVertex *verts = reinterpret_cast<HudVertex *>(allocateHudVertices(24));
        unsigned int *colors = reinterpret_cast<unsigned int *>(allocateHudVertices(8));
        HudVertex *vp = verts;
        unsigned int *cp = colors;
        float s, c;
        const float step = 6.0f;
        for (int i = 0; i < 16; i++, angle += step) {
            sinCosDeg(&s, &c, angle);
            vp[0].x = c;
            vp[0].y = -0.01f;
            vp[0].z = s;
            cp[0] = colorB;
            cp[1] = colorA;
            vp[1].x = c * radius;
            vp[1].y = -0.01f;
            vp[1].z = c * radius;
            vp += 2;
            cp += 2;
        }
        submitHudStrip(verts, 0, colors, 0, 32);
    }
}

void drawHudTexturedQuad(TexTable *table) {
    if (table == 0) {
        return;
    }
    float *data = static_cast<float *>(allocateHudVertices(5));
    data[0] = -1.0f;
    data[1] = 0.0f;
    data[2] = -1.0f;
    data[3] = 1.0f;
    data[4] = 0.0f;
    data[5] = -1.0f;
    data[6] = -1.0f;
    data[7] = 0.0f;
    data[8] = 1.0f;
    data[9] = 1.0f;
    data[10] = 0.0f;
    data[11] = 1.0f;
    data[12] = 0.0f;
    data[13] = 0.0f;
    data[14] = 1.0f;
    data[15] = 0.0f;
    data[16] = 0.0f;
    data[17] = 1.0f;
    data[18] = 1.0f;
    data[19] = 1.0f;
    gVramPool.uploadTexTable(table);
    useStripTexture(table->entries);
    submitHudStrip(data, 0, 0, data + 12, 4);
}

namespace gt2k_menu {

inline void trackTarget(MenuSpring &axis, float target, float rate, float damping) {
    axis.force += (target - axis.position) * rate;
    axis.step(damping);
}

void CarGetMenuCamera::update(PrizeOrbit *orbit, int index, int count) {
    switch (phase) {
    case 0: {
        float radius = orbit->diameter * 0.5f + orbit->radius;
        float width = orbit->width;
        // The opening view uses double precision for the 30 and 80 degree slopes.
        float y = width + radius * 0.57735;
        float z = y * 5.67128;
        float scale = count < 2 ? 3.6000001f : 2.4f;
        setEyeMotion(0.0f, width * 2.0f, radius * scale, 0.2f, 1.0f);
        setEye(0.0f, y, 0.0f);
        setTarget(0.0f, 0.0f, -z);
        setTargetMotion(0.0f, 0.0f, 0.0f, 1.9f, 4.0f);
        phase = 1;
    }
    case 1:
        if (active) {
            active = 0;
            phase = 2;
        }
        break;
    case 2:
        phase = 3;
    case 3:
        if (active) {
            active = 0;
            phase = 4;
        }
        break;
    case 4:
        phase = 5;
    case 5: {
        float x, z;
        computeCameraRotatedOffset(reinterpret_cast<const char *>(orbit), index, &x, &z);
        setTargetMotion(x, orbit->width * 0.3f, z, 1.9f, 4.0f);
        setEyeMotion(x, orbit->width * 1.8f, z + orbit->diameter * 1.6f, 1.9f, 4.0f);
        break;
    }
    }
    updateOrbit__13MenuCarCamera(this, defaultControl);
    trackTarget(eye.x, eyeMotion[0], eyeMotion[3], eyeMotion[4]);
    trackTarget(eye.y, eyeMotion[1], eyeMotion[3], eyeMotion[4]);
    trackTarget(eye.z, eyeMotion[2], eyeMotion[3], eyeMotion[4]);
}

/* Looks from the eye to the target, with the up vector at right angles to the
   view in the vertical plane along z. */
void CarGetMenuCamera::applyView() const {
    const MenuSpring &ex = eye.x, &ey = eye.y, &ez = eye.z;
    const MenuSpring &tx = target.x, &ty = target.y, &tz = target.z;
    float dx = tx.getPosition() - ex.getPosition();
    float dy = ty.getPosition() - ey.getPosition();
    float dz = tz.getPosition() - ez.getPosition();
    float length = EeMath::sqrt(dz * dz + dy * dy);
    if (length < 0.01f && length >= 0.0f)
        length = 0.01f;
    else if (length > -0.01f && length < 0.0f)
        length = -0.01f;
    // The view direction turns into the up vector, which has no x component.
    dx = 0.0f;
    pglLookAt(eye.x.getPosition(), eye.y.getPosition(), eye.z.getPosition(), target.x.getPosition(),
              target.y.getPosition(), target.z.getPosition(), dx, -dz / length, dy / length);
}

void CarGetMenuCamera::markActive() {
    active = 1;
}

CarGetMenuCamera::CarGetMenuCamera() {
    dispatch = &carGetMenuCameraDispatch;
    phase = 0;
    active = 0;
}

extern __attribute__((aligned(8))) const VirtualSlot carGetMenuCameraDispatchSlots[] __asm__("_9gt2k_menu$carGetMenuCameraDispatch") = {
    VIRTUAL_SLOT(__tfQ29gt2k_menu16CarGetMenuCamera),
    VIRTUAL_SLOT(freeCameraBase__9gt2k_menuv),
    VIRTUAL_SLOT(applyMenuCarProjection),
    VIRTUAL_SLOT(applyView__CQ29gt2k_menu16CarGetMenuCamera),
    VIRTUAL_SLOT(cameraBaseDefaultX__Fv),
    VIRTUAL_SLOT(cameraBaseDefaultY),
    VIRTUAL_SLOT(cameraBaseDefaultZ),
    VIRTUAL_SLOT(cameraBaseStoreProjectionMatrix),
    VIRTUAL_SLOT(cameraBaseStoreViewMatrix),
    VIRTUAL_SLOT(updateOrbit__13MenuCarCamera),
};

extern "C" {
extern int rtti_ti_CarGetMenuCamera[3] __asm__("__tiQ29gt2k_menu16CarGetMenuCamera");
void *rtti_tf_CarGetMenuCamera() __asm__("__tfQ29gt2k_menu16CarGetMenuCamera");
void *rtti_tf_CarGetMenuCamera() {
    if (!rtti_ti_CarGetMenuCamera[0]) {
        rtti_tf_MenuCarCamera();
        __rtti_si(rtti_ti_CarGetMenuCamera, "Q29gt2k_menu16CarGetMenuCamera", rtti_ti_MenuCarCamera);
    }
    return rtti_ti_CarGetMenuCamera;
}
}

void freeCameraBase() {
    destroyCameraBase();
}

} // namespace gt2k_menu
