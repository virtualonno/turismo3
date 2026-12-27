#include "core/race/course_wall.h"
#include "core/race/dynamics_conductor.h"
#include "core/race/pit_math.h"
#include "core/race/r5900_math.h"
#include <math.h>
#include <string.h>
#include <new>
#include "core/system/unit_arena_64.h"

extern float raceSine(float angle);
extern float raceCosine(float angle);
extern void notifyCarContact(CarPhysics *car, int type, int edge, float strength);
extern "C" void transformCurrentContacts(PitSlot *slot);
extern "C" void computeWallImpulse(PitSlot *slot, PitVec2 *outImpulse, const PitMat2 *rot, const PitVec2 *vel);
extern "C" void pushOutWallContact(PitSlot *slot, const PitMat2 *);
extern "C" void computeGroundImpulse(PitSlot *slot, PitVec2 *outImpulse, const PitVec2 *vel, const PitVec2 *normal,
                                     const PitVec2 *arm);
extern "C" void computePitFriction(PitSlot *slot, const PitVec2 *normal, const PitVec2 *vel, float *outFriction);

enum { WallOpenCorner = 1, WallHeightOnly = 2 };
enum { ContactOnWall = 1 };

static inline float dot(const PitPosition &a, const PitPosition &b) { return a.x * b.x + a.y * b.y; }

static inline float cross(const PitPosition &a, const PitPosition &b) { return a.x * b.y - a.y * b.x; }

static inline void set(PitPosition &v, float x, float y) {
    v.x = x;
    v.y = y;
}

static inline void normalize(PitPosition &v) {
    float length = eeSqrtf(v.x * v.x + v.y * v.y);
    if (length != 0.0f) {
        float inverse = 1.0f / length;
        set(v, v.x * inverse, v.y * inverse);
    } else {
        set(v, 1.0f, 0.0f);
    }
}

static inline int isOffWall(int flags) { return !(flags & ContactOnWall); }

static inline void keepFlags(PitSlot *slot, int index, unsigned mask) { slot->contacts[index].flags &= mask; }

extern "C" {

static inline int skipsCorners(unsigned short flags) { return !(flags & WallOpenCorner); }

void transformNextContacts(PitSlot *slot);

}

extern "C" void resolvePitSlot(PitSlot *slot) {
    for (int i = 0; i < 8; ++i) {
        unsigned flags = slot->contacts[i].flags;
        PitContact *contact = &slot->contacts[i];
        if (isOffWall(flags)) continue;

        const CourseWallPoint *wall = (const CourseWallPoint *)slot->contacts[i].wall;
        const CourseWallPoint *end = wall->next();
        PitPosition offset;
        PitPosition move;
        set(offset, slot->contacts[i].position.x - wall->x, slot->contacts[i].position.y - -wall->z);
        float along = dot(offset, contact->wallNormal);
        if (along < 0.0f) {
            const CourseWallPoint *before = wall->previous();
            set(move, wall->x - before->x, -wall->z - -before->z);
            normalize(move);
            contact->wallNormal = move;
            slot->contacts[i].wall = (const CoursePosition *)before;
            wall = before;
            set(offset, slot->contacts[i].position.x - wall->x, slot->contacts[i].position.y - -wall->z);
            along = dot(offset, move);
        } else if (along > (end->x - wall->x) * contact->wallNormal.x - (end->z - wall->z) * contact->wallNormal.y) {
            const CourseWallPoint *after = end->next();
            set(move, after->x - end->x, -after->z - -end->z);
            normalize(move);
            contact->wallNormal = move;
            slot->contacts[i].wall = (const CoursePosition *)end;
            wall = end;
            set(offset, slot->contacts[i].position.x - wall->x, slot->contacts[i].position.y - -wall->z);
            along = dot(offset, move);
        }

        if (cross(slot->velocity, slot->contacts[i].wallNormal) >= 0.0f) {
            if (cross(offset, slot->contacts[i].wallNormal) > 0.0f) {
                set(move, wall->x + slot->contacts[i].wallNormal.x * along - slot->contacts[i].position.x,
                    -wall->z + slot->contacts[i].wallNormal.y * along - slot->contacts[i].position.y);
                slot->position += move;

                PitPosition change;
                change = slot->velocity;
                float speed = dot(slot->wallPoint, slot->velocity);
                slot->velocity.x = speed * slot->wallPoint.x;
                slot->velocity.y = speed * slot->wallPoint.y;
                change -= slot->velocity;

                PitPosition arm;
                arm = slot->contacts[i].position;
                arm -= slot->position;
                slot->angVel -= cross(arm, change) * slot->mass * slot->invInertia;
            } else {
                keepFlags(slot, i, ~(unsigned)ContactOnWall);
            }
        } else {
            keepFlags(slot, i, ~(unsigned)ContactOnWall);
        }
    }
}

extern "C" {

void testPitContact(const CourseWallPoint *wall, PitSlot *slot) {
    PitContact *contact, *prev;
    const CourseWallPoint *end = wall->next();
    float x0 = wall->x, y0 = -wall->z;
    float x1 = end->x, y1 = -end->z;
    float dx = x1 - x0, dy = y1 - y0;
    int flags = wall->flags;
    int heightOnly = wall->flags & WallHeightOnly;
    int i;

    prev = slot->contacts;
    for (i = 0; i < 8; ++i, ++prev) {
        if (prev->flags) continue;
        float ax = prev->next.x - x0, ay = prev->next.y - y0;
        float after = dx * ay - dy * ax;
        if (after >= 0.0f) continue;
        float bx = prev->position.x - x0, by = prev->position.y - y0;
        float before = dx * by - dy * bx;
        if (before <= 0.0f) continue;
        float mx = prev->next.x - prev->position.x, my = prev->next.y - prev->position.y;
        if (mx * by - my * bx < 0.0f) continue;
        float cx = prev->position.x - x1, cy = prev->position.y - y1;
        if (mx * cy - my * cx > 0.0f) continue;
        float time = 1.0f;
        float span = before - after;
        if (span != 0.0f) time = before / span;
        if (!(time < prev->hitTime)) continue;
        if (heightOnly) {
            if (time < slot->scale) {
                slot->scale = time;
                slot->checkHeight = 1;
            }
        } else {
            float length = eeSqrtf(dx * dx + dy * dy);
            prev->hitTime = time;
            prev->hit = 1;
            prev->wall = (const CoursePosition *)wall;
            if (length == 0.0f) {
                prev->wallNormal.x = 1.0f;
                prev->wallNormal.y = 0.0f;
            } else {
                prev->wallNormal.x = dx / length;
                prev->wallNormal.y = dy / length;
            }
        }
    }
    if (skipsCorners(flags)) return;

    prev = &slot->contacts[7];
    contact = slot->contacts;
    for (i = 0; i < 8; ++i, prev = contact, ++contact) {
        float ax = x0 - prev->next.x, ay = y0 - prev->next.y;
        float after = (contact->next.x - prev->next.x) * ay - (contact->next.y - prev->next.y) * ax;
        if (after <= 0.0f) continue;
        float ex = contact->position.x - prev->position.x, ey = contact->position.y - prev->position.y;
        float bx = x0 - prev->position.x, by = y0 - prev->position.y;
        float before = ex * by - ey * bx;
        if (before >= 0.0f) continue;
        float px = prev->next.x - prev->position.x, py = prev->next.y - prev->position.y;
        float mx = contact->next.x - contact->position.x, my = contact->next.y - contact->position.y;
        float side0 = px * by - py * bx;
        float cx = x0 - contact->position.x, cy = y0 - contact->position.y;
        float side1 = mx * cy - my * cx;
        if (px * ey - py * ex < 0.0f) {
            if (side0 > 0.0f) continue;
            if (side1 > 0.0f) continue;
        }
        if (mx * ey - my * ex < 0.0f) {
            if (side0 < 0.0f) continue;
            if (side1 < 0.0f) continue;
        }
        if (side0 < 0.0f) continue;
        if (side1 > 0.0f) continue;
        float time = 1.0f;
        float span = before - after;
        if (span != 0.0f) time = before / span;
        if (heightOnly) {
            if (time < slot->scale) {
                slot->scale = time;
                slot->checkHeight = 1;
            }
        } else {
            PitConstraint *edge = &slot->constraints[(i + 7) & 7];
            if (time < edge->hitTime) {
                edge->hit = 1;
                edge->hitTime = time;
                edge->wall = (const CoursePosition *)wall;
            }
        }
    }
}

int findPitContact(PitSlot *slot) {
    PitContact *contact = slot->contacts;
    PitConstraint *edge = slot->constraints;
    int i;
    float maxX = contact->position.x;
    float maxY = contact->position.y;
    float minX = maxX;
    float minY = maxY;
    for (i = 0; i < 8; ++i) {
        float x = contact->position.x;
        float y = contact->position.y;
        if (x < minX) minX = x;
        if (x > maxX) maxX = x;
        if (y < minY) minY = y;
        if (y > maxY) maxY = y;
        x = contact->next.x;
        if (x < minX) minX = x;
        if (x > maxX) maxX = x;
        x = contact->next.y;
        if (x < minY) minY = x;
        if (x > maxY) maxY = x;
        contact->hit = 0;
        contact->hitTime = 2.0f;
        edge->hit = 0;
        edge->hitTime = 2.0f;
        ++contact;
        ++edge;
    }
    slot->course->traceB((CourseCallback)testPitContact, slot, slot->motionSnapshot.hint, minX, -maxY, maxX, -minY);
    float first = 2.0f;
    int hit = -1;
    contact = slot->contacts;
    edge = slot->constraints;
    for (i = 0; i < 8; ++i, ++contact, ++edge) {
        if (contact->hit && !contact->flags && contact->hitTime < first) {
            first = contact->hitTime;
            hit = i;
        }
        if (edge->hit && edge->hitTime < first) {
            first = edge->hitTime;
            hit = i + 8;
        }
    }
    if (hit < 0) return 0;
    slot->hitTime = (slot->endHeight - slot->startHeight) * first + slot->startHeight;
    if (hit < 8) {
        slot->hasWallHit = 1;
        slot->wallEdge = hit;
        slot->wall = slot->contacts[hit].wall;
        slot->wallPoint = slot->contacts[hit].wallNormal;
        slot->hitTrack |= true;
        if (slot->wallEdge < 4) slot->hitFront |= true;
        else slot->hitRear |= true;
    } else {
        slot->hasGroundHit = 1;
        slot->groundEdge = hit - 8;
        slot->hitTrack |= true;
        if (hit < 3) slot->hitFront |= true;
        if (hit >= 4 && hit <= 6) slot->hitRear |= true;
    }
    return 1;
}

}

void PitSlot::checkHeightLimit(float height) {
    if (checkHeight) {
        float limit = (endHeight - startHeight) * scale + startHeight;
        if (height > limit)
            aboveLimit = 1;
    }
}

extern "C" {

void tracePitSurface(const CourseWallPoint *wall, PitSlot *slot) {
    PitContact *contacts = slot->contacts;
    const CourseWallPoint *end = wall->next();
    float x0 = wall->x, y0 = -wall->z;
    float x1 = end->x, y1 = -end->z;
    float dx = x1 - x0, dy = y1 - y0;
    for (int i = 0; i < 16; ++i) {
        int corner = i & 7;
        if (contacts[corner].flags) continue;
        const PitPosition &other = contacts[(i < 8 ? i + 7 : i + 1) & 7].next;
        PitContact *contact = &contacts[corner];
        float ax = contact->next.x - x0, ay = contact->next.y - y0;
        if (dx * ay - dy * ax >= 0.0f) continue;
        float bx = other.x - x0, by = other.y - y0;
        if (dx * by - dy * bx <= 0.0f) continue;
        float ex = contact->next.x - other.x, ey = contact->next.y - other.y;
        if (ex * by - ey * bx < 0.0f) continue;
        float cx = other.x - x1, cy = other.y - y1;
        if (ex * cy - ey * cx > 0.0f) continue;

        float along = ax * dx + ay * dy;
        float lengthSq = dx * dx + dy * dy;
        PitPosition push;
        if (along < 0.0f) {
            float edgeSq = ex * ex + ey * ey;
            float t = edgeSq == 0.0f ? 0.0f : (-bx * ex - by * ey) / edgeSq;
            push.x = t * ex + bx;
            push.y = t * ey + by;
            slot->next -= push;
            transformNextContacts(slot);
        } else if (along > lengthSq) {
            float edgeSq = ex * ex + ey * ey;
            float t = edgeSq == 0.0f ? 0.0f : (-cx * ex - cy * ey) / edgeSq;
            push.x = t * ex + cx;
            push.y = t * ey + cy;
            slot->next -= push;
            transformNextContacts(slot);
        } else {
            float inverse = (guardPitWallNormal && lengthSq == 0.0f) ? 1.0f : eeInvSqrtf(lengthSq);
            if (lengthSq != 0.0f) along /= lengthSq;
            push.x = along * dx - ax;
            push.y = along * dy - ay;
            if (push.x * push.x + push.y * push.y > 0.25f) {
                if (i < 8) {
                    float t = 1.0f - along;
                    push.x = t * dx;
                    push.y = t * dy;
                } else {
                    float t = -along;
                    push.x = t * dx;
                    push.y = t * dy;
                }
                slot->next += push;
                transformNextContacts(slot);
            } else {
                slot->next += push;
                transformNextContacts(slot);
                contact->wall = (const CoursePosition *)wall;
                contact->flags |= 1;
                contact->wallNormal.x = dx * inverse;
                contact->wallNormal.y = dy * inverse;
            }
        }
    }
}

void finishPitMotion(PitSlot *slot) {
    PitContact *c = slot->contacts;
    float maxX = c->next.x;
    float maxY = c->next.y;
    float x = maxX;
    float minX = maxX;
    float y = maxY;
    float minY = maxY;
    int i = 1;
    goto start;
    do {
        x = c->next.x;
        y = c->next.y;
    start:
        if (x < minX) minX = x;
        if (x > maxX) maxX = x;
        if (y < minY) minY = y;
        if (y > maxY) maxY = y;
        ++i;
        ++c;
    } while (i < 8);
    slot->course->traceB((CourseCallback)tracePitSurface, slot, slot->motionSnapshot.hint, minX, -maxY, maxX, -minY);
}

void resolvePitWallHit(PitSlot *slot) {
    PitVec2 impulse;
    PitMat2 rot;
    rot.row0.x = raceSine(slot->angle);
    float c = raceCosine(slot->angle);
    rot.row0.y = -c;
    rot.row1.x = c;
    rot.row1.y = rot.row0.x;

    PitVec2 vel;
    PitVec2 rPerp;
    mulMatPerp(&rPerp, rot, *(const PitVec2 *)&slot->constraints[slot->wallEdge].point);
    vel.x = slot->velocity.x - slot->angVel * rPerp.x;
    vel.y = slot->velocity.y - slot->angVel * rPerp.y;

    computeWallImpulse(slot, &impulse, &rot, &vel);
    float friction[3];
    computePitFriction(slot, &impulse, &vel, friction);
    PitVec2 localImp;
    mulMatTVec(&localImp, rot, impulse);
    impulse.x += friction[0];
    impulse.y += friction[1];
    pushOutWallContact(slot, &rot);

    slot->contacts[slot->wallEdge].flags |= 1;
    slot->velocity.x += impulse.x * slot->invMass;
    slot->velocity.y += impulse.y * slot->invMass;
    int negZ = (slot->velocityZ < 0.0f);
    slot->velocityZ += friction[2] * slot->invMass;
    if ((negZ && slot->velocityZ > 0.0f) || (!negZ && slot->velocityZ < 0.0f)) {
        slot->velocityZ = 0.0f;
    }
    slot->angVel += pitCross(*(const PitVec2 *)&slot->constraints[slot->wallEdge].point, localImp) * slot->invInertia;
}

void computeWallImpulse(PitSlot *slot, PitVec2 *outImpulse, const PitMat2 *rot, const PitVec2 *vel) {
    PitVec2 perp;
    perp.x = -slot->wallPoint.y;
    perp.y = slot->wallPoint.x;
    PitVec2 localPerp;
    mulMatTVec(&localPerp, *rot, perp);
    float invK = -pitCross(*(const PitVec2 *)&slot->constraints[slot->wallEdge].point, localPerp) * slot->invInertia;
    PitVec2 worldArmPerp;
    mulMatPerp(&worldArmPerp, *rot, *(const PitVec2 *)&slot->constraints[slot->wallEdge].point);
    float denom = slot->invMass + pitDot(worldArmPerp, perp) * invK;
    float j = (denom == 0.0f) ? 0.0f : (pitDot(*vel, perp) * -1.05f) / denom;
    outImpulse->x = j * perp.x;
    outImpulse->y = j * perp.y;
    float mag = j;
    if (mag < 0.0f) {
        mag = -mag;
    }
    slot->damage += mag / 100000.0f;
    notifyCarContact(slot->owner, 0, slot->wallEdge, mag);
}

void pushOutWallContact(PitSlot *slot, const PitMat2 *) {
    const float *seg = (const float *)slot->wall;
    PitVec2 base;
    base.x = seg[0];
    base.y = -seg[2];
    PitPosition contact;
    contact = slot->contacts[slot->wallEdge].position;
    PitVec2 diff;
    subVec(&diff, *(const PitVec2 *)&contact, base);
    if (pitCross(diff, *(const PitVec2 *)&slot->wallPoint) > 0.0f) {
        float lenSq = pitDot(*(const PitVec2 *)&slot->wallPoint, *(const PitVec2 *)&slot->wallPoint);
        float t = (lenSq == 0.0f) ? 1.0f : pitDot(diff, *(const PitVec2 *)&slot->wallPoint) / lenSq;
        PitVec2 push;
        push.x = t * slot->wallPoint.x + base.x - contact.x;
        push.y = t * slot->wallPoint.y + base.y - contact.y;
        slot->position.x += push.x;
        slot->position.y += push.y;
        transformCurrentContacts(slot);
    }
}

void resolvePitGroundHit(PitSlot *slot) {
    PitVec2 impulse;
    PitMat2 rot;
    rot.row0.x = raceSine(slot->angle);
    float c = raceCosine(slot->angle);
    rot.row0.y = -c;
    rot.row1.x = c;
    rot.row1.y = rot.row0.x;

    PitVec2 normal, vel, arm;
    PitConstraint *edge = &slot->constraints[slot->groundEdge];
    const CoursePosition *point = edge->wall;
    float x = point->x, y = -point->z;
    arm.x = x - slot->position.x;
    arm.y = y - slot->position.y;
    mulMatVec(&normal, rot, *(const PitVec2 *)&edge->normal);
    vel.x = slot->velocity.x - slot->angVel * arm.y;
    vel.y = slot->velocity.y + slot->angVel * arm.x;
    computeGroundImpulse(slot, &impulse, &vel, &normal, &arm);
    float friction[3];
    computePitFriction(slot, &impulse, &vel, friction);
    float moment = pitCross(arm, impulse);
    impulse.x += friction[0];
    impulse.y += friction[1];
    slot->angVel += moment * slot->invInertia;
    slot->velocity.x += impulse.x * slot->invMass;
    slot->velocity.y += impulse.y * slot->invMass;
    int negZ = slot->velocityZ < 0.0f;
    slot->velocityZ += friction[2] * slot->invMass;
    if ((negZ && slot->velocityZ > 0.0f) || (!negZ && slot->velocityZ < 0.0f)) {
        slot->velocityZ = 0.0f;
    }
}

void computeGroundImpulse(PitSlot *slot, PitVec2 *outImpulse, const PitVec2 *vel, const PitVec2 *normal,
                          const PitVec2 *arm) {
    float c = pitCross(*arm, *normal);
    float denom = slot->invMass + (c * c) * slot->invInertia;
    float j = (denom == 0.0f) ? 0.0f : (pitDot(*vel, *normal) * -1.05f) / denom;
    outImpulse->x = j * normal->x;
    outImpulse->y = j * normal->y;
    float mag = j;
    if (mag < 0.0f) {
        mag = -mag;
    }
    slot->damage += mag / 100000.0f;
    notifyCarContact(slot->owner, 0, slot->groundEdge + 8, mag);
}

void computePitFriction(PitSlot *slot, const PitVec2 *normal, const PitVec2 *vel, float *outFriction) {
    float nx = normal->x;
    float ny = normal->y;
    float lenSq = nx * nx + ny * ny;
#if !GT3_EXTENDED_PHYSICS
    float scale = (vel->x * nx + vel->y * ny) / lenSq;
    float t[3];
    t[0] = scale * nx - vel->x;
    t[1] = scale * ny - vel->y;
    t[2] = -slot->velocityZ;
    float tSq = t[0] * t[0] + t[1] * t[1] + t[2] * t[2];
    float invT = eeRsqrtf(1.0f, tSq);
    float mag = eeSqrtf(lenSq) * 0.5f * invT;
    float limit = slot->mass;
    if (mag > limit) {
        mag = limit;
    }
    outFriction[0] = mag * t[0];
    outFriction[1] = mag * t[1];
    outFriction[2] = mag * t[2];
#else
    float scale;
    if (lenSq != 0.0f) {
        scale = (vel->x * nx + vel->y * ny) / lenSq;
    } else {
        scale = 0.0f;
    }
    float t[3];
    t[0] = scale * nx - vel->x;
    t[1] = scale * ny - vel->y;
    t[2] = -slot->velocityZ;
    float tSq = t[0] * t[0] + t[1] * t[1] + t[2] * t[2];
    if (tSq == 0.0f) {
        outFriction[0] = 0.0f;
        outFriction[1] = 0.0f;
        outFriction[2] = 0.0f;
    } else {
        float invT = eeInvSqrtf(tSq);
        float len = eeSqrtf(lenSq);
        float mag = len * 0.5f * invT;
        float limit = slot->mass;
        if (mag > limit) {
            mag = limit;
        }
        outFriction[0] = mag * t[0];
        outFriction[1] = mag * t[1];
        outFriction[2] = mag * t[2];
    }
#endif
}

}
