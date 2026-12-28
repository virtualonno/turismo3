#include "gt3/compiler.h"
#include "core/race/course_wall.h"
#include "core/race/dynamics_conductor.h"
#include "core/race/pit_body_layout.h"
#include "core/race/r5900_math.h"
#include "core/system/video_mode.h"
#include <math.h>
#include <string.h>
#include <new>
#include "core/system/unit_arena_64.h"

struct ContactPose {
    float x, y, z, angle;
};

struct ContactBody {
    unsigned char header[904];
    float radius, start;
    ContactPose position;
    float end;
    ContactPose next, delta, velocity;
    unsigned char bounds[24];
    int initialized;
    unsigned char reserved[68];
    int flags[6];
    int pad;
    CarPhysics *car;
    float savedX, savedY, savedZ;
    float savedVX, savedVY, savedVZ;
    float savedAngle, savedRotation;
    unsigned char padding[36];
    ContactBody *bodies;
    float distance[8], squared[8];
    float scale;
    unsigned char tail[16];
};

int pitContactStateSize(PitSlot *slot);
void integratePitSlot(PitSlot *slot);

extern "C" {

void sinCosPair(float angle, float *sine, float *cosine);
void setContactVibration(CarPhysics *car, float strength, int type, int edge);
void resolvePitSlot(PitSlot *slot);
void transformCurrentContacts(PitSlot *slot);
void transformNextContacts(PitSlot *slot);

void configurePitSlotBody(PitSlot *slot, int index, RaceCourse *course, float axleFront, float axleRear,
                          float bodyWidth, float marginX, float marginY, float mass, float yawInertia,
                          CarPhysics *car) {
    float halfWidth = bodyWidth * 0.5f;
    yawInertia *= 10.0f;

    slot->slotIndex = index;
    slot->course = course;
    slot->owner = car;
    slot->bodyFront = axleFront;
    slot->bodyRear = axleRear;
    slot->bodyHalfWidth = halfWidth;
    slot->marginX = marginX;
    slot->marginY = marginY;
    slot->mass = mass;
    slot->yawInertia = yawInertia;
    slot->invMass = 1.0f / mass;
    slot->invInertia = 1.0f / yawInertia;

    // Car outline as an octagon: the front corners are cut by marginX, the rear ones by marginY.
    slot->contacts[0].localPos.x = halfWidth; slot->contacts[0].localPos.y = axleFront - marginX;
    slot->contacts[1].localPos.x = halfWidth - marginX; slot->contacts[1].localPos.y = axleFront;
    slot->contacts[2].localPos.x = -halfWidth + marginX; slot->contacts[2].localPos.y = axleFront;
    slot->contacts[3].localPos.x = -halfWidth; slot->contacts[3].localPos.y = axleFront - marginX;
    slot->contacts[4].localPos.x = -halfWidth; slot->contacts[4].localPos.y = -axleRear + marginY;
    slot->contacts[5].localPos.x = -halfWidth + marginY; slot->contacts[5].localPos.y = -axleRear;
    slot->contacts[6].localPos.x = halfWidth - marginY; slot->contacts[6].localPos.y = -axleRear;
    slot->contacts[7].localPos.x = halfWidth; slot->contacts[7].localPos.y = -axleRear + marginY;

    float radiusSq = 0.0f;
    for (int i = 0; i < 8; ++i) {
        const PitPosition &from = slot->contacts[i].localPos;
        const PitPosition &to = slot->contacts[(i + 1) & 7].localPos;

        float x = from.x;
        float y = from.y;
        float length = eeSqrtf(x * x + y * y);
        slot->contacts[i].localDir.x = x / length;
        slot->contacts[i].localDir.y = y / length;
        slot->contacts[i].flags = 0;
        slot->contacts[i].wall = 0;

        slot->constraints[i].ground = 0;
        slot->constraints[i].point = from;
        slot->constraints[i].endPoint = to;
        x = to.y - from.y;
        y = -(to.x - from.x);
        length = eeSqrtf(x * x + y * y);
        slot->constraints[i].normal.x = x / length;
        slot->constraints[i].normal.y = y / length;
        slot->constraints[i].bias = -slot->constraints[i].normal.x * from.x - slot->constraints[i].normal.y * from.y;

        float distanceSq = from.x * from.x + from.y * from.y;
        if (distanceSq > radiusSq) radiusSq = distanceSq;
    }
    slot->radius = eeSqrtf(radiusSq);

    slot->enabled = 1;
    slot->initialized = 0;
    slot->impactTimer = 0;
    slot->impactPeak = 0.0f;
    slot->shakeTimer = 0;
    slot->shakePeak = 0.0f;
}

void bindContactBodies(ContactBody *body, ContactBody *others, int count) {
    body->bodies = others;
    for (int i = 0; i < count; ++i) {
        float radius = body->radius + others[i].radius;
        body->distance[i] = radius;
        body->squared[i] = radius * radius;
    }
}

void startContactMotion(ContactBody *body, float scale) {
    body->scale = scale;
    body->end = 1.0f;
    body->position.x = body->savedX;
    body->position.y = body->savedY;
    body->position.z = body->savedZ;
    body->position.angle = body->savedAngle;
    body->velocity.x = body->savedVX;
    body->velocity.y = body->savedVY;
    body->velocity.z = body->savedVZ;
    body->velocity.angle = body->savedRotation;
    body->flags[0] = 0;
    body->flags[1] = 0;
    body->flags[3] = 0;
    body->flags[2] = 0;
    body->flags[4] = 0;
    body->flags[5] = 0;
    body->start = 0.0f;
    if (body->initialized) ((PitSlot *)body)->advanceContacts();
    else {
        body->initialized = 1;
        transformCurrentContacts((PitSlot *)body);
    }
}

void setPitSlotEnabled(PitSlot *slot, int enabled) {
    if (slot->enabled && !enabled) {
        for (int i = 0; i < 8; ++i)
            slot->contacts[i].flags &= ~2u;
    }
    slot->enabled = enabled;
}

void updatePitSlot(PitSlot *slot) {
    integratePitSlot(slot);
    resolvePitSlot(slot);
}

void predictContactMotion(ContactBody *body) {
    float step = (body->end - body->start) * body->scale;
    body->delta.x = body->velocity.x * step;
    body->delta.y = body->velocity.y * step;
    body->delta.z = body->velocity.z * step;
    body->delta.angle = body->velocity.angle * step;
    body->next.x = body->position.x + body->delta.x;
    body->next.y = body->position.y + body->delta.y;
    body->next.z = body->position.z + body->delta.z;
    body->next.angle = body->position.angle + body->delta.angle;
    ((PitSlot *)body)->updateBounds();
    transformNextContacts((PitSlot *)body);
}

}

void PitSlot::resetMotion() {
    hasCarHit = 0;
    hasWallHit = 0;
    hasGroundHit = 0;
    checkHeight = 0;
    scale = 2.0f;
}

extern "C" {

void advanceContactMotion(ContactBody *body, float time) {
    float span = body->end - body->start;
    float step = span != 0.0f ? (time - body->start) / span : 0.0f;
    body->delta.x *= step;
    body->delta.y *= step;
    body->delta.z *= step;
    body->delta.angle *= step;
    body->position.x += body->delta.x;
    body->position.y += body->delta.y;
    body->position.z += body->delta.z;
    body->position.angle += body->delta.angle;
    body->start = time;
    transformCurrentContacts((PitSlot *)body);
}

}

void PitSlot::advanceContacts() {
    for (int i = 0; i < 8; ++i)
        contacts[i].position = contacts[i].next;
}

extern "C" {

void transformCurrentContacts(PitSlot *slot) {
    float s, c;
    sinCosPair(slot->angle, &s, &c);
    for (int i = 0; i < 8; ++i) {
        slot->contacts[i].position.x = c * slot->contacts[i].localPos.x - s * slot->contacts[i].localPos.y + slot->position.x;
        slot->contacts[i].position.y = s * slot->contacts[i].localPos.x + c * slot->contacts[i].localPos.y + slot->position.y;
    }
}

void transformNextContacts(PitSlot *slot) {
    float s, c;
    sinCosPair(slot->nextAngle, &s, &c);
    for (int i = 0; i < 8; ++i) {
        slot->contacts[i].next.x = c * slot->contacts[i].localPos.x - s * slot->contacts[i].localPos.y + slot->next.x;
        slot->contacts[i].next.y = s * slot->contacts[i].localPos.x + c * slot->contacts[i].localPos.y + slot->next.y;
    }
}

}

void PitSlot::updateBounds() {
    float r = radius;
    if (delta.x < 0.0f) {
        lower.x = next.x - r;
        upper.x = position.x + r;
    } else {
        lower.x = position.x - r;
        upper.x = next.x + r;
    }
    if (delta.y < 0.0f) {
        lower.y = next.y - r;
        upper.y = position.y + r;
    } else {
        lower.y = position.y - r;
        upper.y = next.y + r;
    }
    extent.x = upper.x - lower.x;
    extent.y = upper.y - lower.y;
}

extern "C" {

#if GT3_EXTENDED_PHYSICS
// Takes the whole turns off a heading once it has wound up eight of them.
float wrapContactAngle(float angle) {
    // Starts as the half turn that rounds the count to the nearest whole turn.
    float turns = 3.14159274f;
    int count = (int)((fabsf(angle) + turns) / 6.28318548f);
    if (count < 8) {
        return angle;
    }
    turns = count;
    if (angle < 0.0f) {
        return angle + turns * 6.28318548f;
    }
    return angle + turns * -6.28318548f;
}

float clampContactSpin(float spin) {
    if (fabsf(spin) < 62.831856f) {
        return spin;
    }
    return spin < 0.0f ? -62.831856f : 62.831856f;
}
#endif

void snapshotContactState(PitSlot *slot) {
    slot->motionSnapshot.position[0] = slot->next.x;
    slot->motionSnapshot.position[1] = slot->next.y;
    slot->motionSnapshot.position[2] = slot->nextZ;
    slot->motionSnapshot.velocity[0] = slot->velocity.x;
    slot->motionSnapshot.velocity[1] = slot->velocity.y;
    slot->motionSnapshot.velocity[2] = slot->velocityZ;
#if GT3_EXTENDED_PHYSICS
    slot->motionSnapshot.heading = wrapContactAngle(slot->nextAngle);
    slot->motionSnapshot.yawRate = clampContactSpin(slot->angVel);
#else
    slot->motionSnapshot.heading = slot->nextAngle;
    slot->motionSnapshot.yawRate = slot->angVel;
#endif
}

}

static inline float exactAbs(float value) {
    __asm__ volatile("abs.s %0, %1" : "=f"(value) : "f"(value));
    return value;
}

extern "C" void stepContactSpin(PitSlot *slot, float time) {
    if (exactAbs(slot->velocity.x) < 1.0f && exactAbs(slot->velocity.y) < 1.0f && time < 0.1f) {
        slot->angVel += slot->owner->state.f_523 / 100.0f * 20.0f * slot->spinScale;
        predictContactMotion(reinterpret_cast<ContactBody *>(slot));
    }
}

void PitSlot::translate(float x, float y) {
    position.x += x;
    position.y += y;
    PitContact *p = contacts;
    for (int i = 0; i < 8; ++i, ++p) {
        p->position.x += x;
        p->position.y += y;
    }
}

int PitSlot::busy() {
    int result = 0;
    if (hitTrack || hitCar) {
        result = 1;
    }
    return result;
}

int pitSlotEntryIndex(unsigned int slot) {
    return reinterpret_cast<PitSlot *>(slot)->hitTrack;
}

int pitSlotExitIndex(unsigned int slot) {
    return reinterpret_cast<PitSlot *>(slot)->hitCar;
}

ee_u64 pitSlotIsBlocked(void) {
    return 0;
}

int pitSlotFrontHitIndex(unsigned int slot) {
    return reinterpret_cast<PitSlot *>(slot)->hitFront;
}

int pitSlotRearHitIndex(unsigned int slot) {
    return reinterpret_cast<PitSlot *>(slot)->hitRear;
}

int pitSlotAboveLimit(unsigned int slot) {
    return ((PitSlot *)slot)->aboveLimit;
}

extern "C" {

void updateContactImpact(PitSlot *slot, CarPhysics *car) {
    float d = slot->damage;
    if (d > 0.0f && (!slot->shakeTimer || d > slot->shakePeak)) {
        float scaled = d + d;
        if (scaled > 1.0f) {
            scaled = 1.0f;
        }
        setContactVibration(car, scaled, -1, -1);
        slot->shakeTimer = 60;
        slot->shakePeak = slot->damage;
    } else {
        setContactVibration(car, 0.0f, -1, -1);
        if (--slot->shakeTimer < 0) {
            slot->shakeTimer = 0;
        }
        slot->shakePeak *= 0.98f;
    }
    if (slot->damage > 1.0f) {
        slot->damage = 1.0f;
    }
    float *out = &car->state.curbRumbleBase;
    const int kHoldFrames = VideoFrameRate * 2 / 5;
    if (slot->impactTimer > 0) {
        if (slot->damage > slot->impactPeak) {
            if (slot->damage > *out) {
                *out = slot->damage;
            }
            slot->impactPeak = slot->damage;
            slot->impactTimer = kHoldFrames;
        } else {
            if (--slot->impactTimer == 0) {
                *out = 0.0f;
            }
        }
    } else if (slot->damage > 0.0f) {
        *out = slot->damage;
        slot->impactTimer = kHoldFrames;
        slot->impactPeak = slot->damage;
    }
}

struct ContactCourseDataView {
    CourseData *data;
};

void *saveContactState(PitSlot *slot, void *buffer) {
    PitContact *dst = (PitContact *)buffer;
    ((int *)dst)[1] = pitContactStateSize(slot);
    CourseData *courseData = reinterpret_cast<const ContactCourseDataView *>(slot->course)->data;
    ((int *)dst)[0] = 0;
    dst = (PitContact *)((int *)dst + 2);
    const CoursePosition *base = reinterpret_cast<const CoursePosition *>(courseData->info->walls);
    for (int i = 0; i < 8; ++i) {
        dst[i] = slot->contacts[i];
        dst[i].wall = (const CoursePosition *)(dst[i].wall - base);
    }
    return &dst[8];
}

void *restoreContactState(PitSlot *slot, void *buffer) {
    PitContact *dst = (PitContact *)buffer;
    int flag = ((int *)dst)[0];
    int size = ((int *)dst)[1];
    dst = (PitContact *)((int *)dst + 2);
    if (flag != 0) {
        return (char *)dst + size;
    }
    CourseData *courseData = reinterpret_cast<const ContactCourseDataView *>(slot->course)->data;
    const CoursePosition *base = reinterpret_cast<const CoursePosition *>(courseData->info->walls);
    for (int i = 0; i < 8; ++i) {
        char savedLocalPos[8];
        char savedLocalDir[8];
        memcpy(savedLocalPos, &slot->contacts[i].localPos, 8);
        memcpy(savedLocalDir, &slot->contacts[i].localDir, 8);
        slot->contacts[i] = dst[i];
        slot->contacts[i].wall = base + (int)dst[i].wall;
        memcpy(&slot->contacts[i].localPos, savedLocalPos, 8);
        memcpy(&slot->contacts[i].localDir, savedLocalDir, 8);
    }
    return &dst[8];
}

}

int pitContactStateSize(PitSlot *) {
    return 552;
}
