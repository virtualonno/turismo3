#include "core/race/course_wall.h"
#include "core/race/dynamics_conductor.h"
#include "core/race/pit_math.h"
#include "core/race/r5900_math.h"
#include <new>
#include "core/system/unit_arena_64.h"

extern float raceSine(float angle);
extern float raceCosine(float angle);
extern void notifyCarContact(CarPhysics *car, int type, int edge, float strength);
float computePitImpulse(PitSlot *slot, PitVec2 *outImpulse, const PitMat2 *rotA, const PitMat2 *rotB);
void applyPitContactCorrection(PitSlot *slot, const PitMat2 *rotA, const PitMat2 *rotB);
extern "C" int hasCollisionPair(CourseInfo *table, int a, int b);

struct PitCourseDataView {
    CourseData *data;
};

void integratePitSlot(PitSlot *slot) {
    if (!slot->enabled)
        return;

    for (int i = 0; i < 8; ++i) {
        PitContact *contact = &slot->contacts[i];
        if (!(contact->flags & 2))
            continue;

        PitSlot *other = &slot->slots[contact->otherSlot];
        PitContact *e0 = &other->contacts[contact->otherEdge];
        PitContact *e1 = &other->contacts[(contact->otherEdge + 1) & 7];
        const PitVec2 *p0 = (const PitVec2 *)&e0->position;

        PitVec2 rel(contact->position.x - p0->x, contact->position.y - p0->y);
        PitVec2 edge(e1->position.x - p0->x, e1->position.y - p0->y);

        float invLenSq = 1.0f / (edge.x * edge.x + edge.y * edge.y);
        float t = (rel.x * edge.x + rel.y * edge.y) * invLenSq;
        if (t < 0.0f || t > 1.0f) {
            contact->flags &= ~2u;
            continue;
        }

        if (rel.x * edge.y - rel.y * edge.x > 0.0f) {
            contact->flags &= ~2u;
        } else {
            PitVec2 corr(edge.x * t - rel.x, edge.y * t - rel.y);
            corr *= 0.5f;
            ((PitVec2 &)slot->position) += corr;
            ((PitVec2 &)other->position) -= corr;
        }

        PitVec2 rv;
        rv = *(PitVec2 *)&slot->velocity;
        rv -= *(PitVec2 *)&other->velocity;
        if (rv.x * edge.y - rv.y * edge.x < 0.0f) {
            float vProj = (rv.x * edge.x + rv.y * edge.y) * invLenSq;
            edge *= vProj;
            edge -= rv;
            edge *= 0.5f;
            ((PitVec2 &)slot->velocity) += edge;
            ((PitVec2 &)other->velocity) -= edge;
        }
    }
}

int PitSlot::detectCollision(int otherIndex) {
    if (!enabled)
        return 0;

    PitSlot *other = &slots[otherIndex];
    if (!other->enabled)
        return 0;

    if (motionSnapshot.hint != other->motionSnapshot.hint) {
        CourseInfo *table = reinterpret_cast<const PitCourseDataView *>(course)->data->info;
        if (!hasCollisionPair(table, motionSnapshot.hint, other->motionSnapshot.hint))
            return 0;
    }

    // Broad-phase AABB and swept closest-point separation test between the two slots.
    float dx = other->upper.x - lower.x;
    float dy = other->upper.y - lower.y;
    if (dx < 0.0f)
        return 0;
    if (dy < 0.0f)
        return 0;
    if (other->extent.x + extent.x < dx)
        return 0;
    if (other->extent.y + extent.y < dy)
        return 0;

    PitVec2 relPos;
    PitVec2 relDelta;
    subVec(&relDelta, *(const PitVec2 *)&other->delta, *(const PitVec2 *)&delta);
    float relDeltaLenSq = pitDot(relDelta, relDelta);
    subVec(&relPos, *(const PitVec2 *)&other->position, *(const PitVec2 *)&position);
    float proj = (-relPos.x) * relDelta.x - relPos.y * relDelta.y;
    PitVec2 closest;
    if (proj <= 0.0f) {
        closest = relPos;
    } else if (relDeltaLenSq <= proj) {
        closest.x = relPos.x + relDelta.x;
        closest.y = relPos.y + relDelta.y;
    } else {
        float s = proj / relDeltaLenSq;
        closest.x = relPos.x + relDelta.x * s;
        closest.y = relPos.y + relDelta.y * s;
    }
    if (pairDistSq[otherIndex] < closest.x * closest.x + closest.y * closest.y)
        return 0;

    // Transform the other car's eight corner points into this car's start/end local frames.
    PitVec2 relNext;
    subVec(&relNext, *(const PitVec2 *)&other->next, *(const PitVec2 *)&next);
    float dAngle0 = other->angle - angle;
    float dAngle1 = other->nextAngle - nextAngle;

    float c0 = raceCosine(-angle);
    float sin0 = raceSine(-angle);
    float c1 = raceCosine(-nextAngle);
    float sin1 = raceSine(-nextAngle);

    PitVec2 p0(sin0 * relPos.x - c0 * relPos.y, c0 * relPos.x + sin0 * relPos.y);
    PitVec2 p1(sin1 * relNext.x - c1 * relNext.y, c1 * relNext.x + sin1 * relNext.y);

    float cd0 = raceCosine(dAngle0);
    float sd0 = raceSine(dAngle0);
    float cd1 = raceCosine(dAngle1);
    float sd1 = raceSine(dAngle1);

    float bestH = 2.0f;
    int bestJ = -1;
    int bestI = -1;
    PitVec2 bestPos;

    // Sweep each active corner against our eight hull edges for the earliest impact fraction.
    for (int j = 0; j < 8; ++j) {
        if (other->contacts[j].flags != 0)
            continue;

        const PitVec2 &pt = *(const PitVec2 *)&other->constraints[j].point;
        PitVec2 a;
        PitVec2 b;
        a.x = sd0 * pt.x - cd0 * pt.y + p0.x;
        a.y = cd0 * pt.x + sd0 * pt.y + p0.y;
        b.x = sd1 * pt.x - cd1 * pt.y + p1.x;
        b.y = cd1 * pt.x + sd1 * pt.y + p1.y;

        for (int i = 0; i < 8; ++i) {
            float db = b.x * constraints[i].normal.x + b.y * constraints[i].normal.y + constraints[i].bias;
            float da = a.x * constraints[i].normal.x + a.y * constraints[i].normal.y + constraints[i].bias;
            if (db > 0.0f || da < 0.0f)
                continue;

            PitVec2 e0;
            PitVec2 e1;
            PitVec2 move;
            e0.x = constraints[i].point.x - a.x;
            e0.y = constraints[i].point.y - a.y;
            e1.x = constraints[i].endPoint.x - a.x;
            e1.y = constraints[i].endPoint.y - a.y;
            move.x = b.x - a.x;
            move.y = b.y - a.y;
            float cr0 = pitCross(e0, move);
            float cr1 = pitCross(e1, move);
            if ((cr0 < 0.0f && cr1 < 0.0f) || (cr0 > 0.0f && cr1 > 0.0f))
                continue;

            float denom = da - db;
            float t = 1.0f;
            if (denom != 0.0f)
                t = da / denom;
            float h = (endHeight - startHeight) * t + startHeight;
            int out = (h < 0.0f || h > 1.0f);
            if (out)
                continue;

            if (h < bestH) {
                bestH = h;
                bestJ = j;
                bestI = i;
                bestPos.x = a.x + move.x * t;
                bestPos.y = a.y + move.y * t;
            }
        }
    }

    // Record the earliest crossing and flag the struck side on both cars.
    if (bestJ < 0)
        return 0;

    if ((hasCarHit || hasWallHit) && hitTime < bestH)
        return 0;

    selfEdge = bestI;
    hitTime = bestH;
    otherSlot = otherIndex;
    otherEdge = bestJ;
    hasCarHit = 1;
    contactOffset = *(PitPosition *)&bestPos;
    hitCar = 1;
    if (selfEdge < 3) {
        hitFront = 1;
    } else if (selfEdge >= 4 && selfEdge < 7) {
        hitRear = 1;
    }
    int oe = otherEdge;
    other->hitCar = 1;
    if (oe < 4) {
        other->hitFront = 1;
    } else {
        other->hitRear = 1;
    }
    return 1;
}

void resolvePitContactPair(PitSlot *slot) {
    PitSlot *other = &slot->slots[slot->otherSlot];
    PitContact *contact = &other->contacts[slot->otherEdge];

    PitVec2 impulse;
    PitMat2 rotA;
    PitMat2 rotB;
    rotA.row0.x = raceSine(slot->angle);
    rotA.row1.x = raceCosine(slot->angle);
    rotA.row0.y = -rotA.row1.x;
    rotA.row1.y = rotA.row0.x;
    rotB.row0.x = raceSine(other->angle);
    rotB.row1.x = raceCosine(other->angle);
    rotB.row0.y = -rotB.row1.x;
    rotB.row1.y = rotB.row0.x;

    float j = computePitImpulse(slot, &impulse, &rotA, &rotB);
    float dmg = (j < 0.0f ? -j : j) / 15000.0f;
    slot->damage += dmg;
    other->damage += dmg;

    applyPitContactCorrection(slot, &rotA, &rotB);

    PitVec2 localImpA;
    mulMatTVec(&localImpA, rotA, impulse);
    slot->velocity.x += impulse.x * slot->invMass;
    slot->velocity.y += impulse.y * slot->invMass;
    slot->angVel += pitCross(*(const PitVec2 *)&slot->contactOffset, localImpA) * slot->invInertia;

    contact->flags |= 2;
    contact->otherSlot = slot->slotIndex;
    contact->otherEdge = slot->selfEdge;

    other->velocity.x -= impulse.x * other->invMass;
    other->velocity.y -= impulse.y * other->invMass;

    PitVec2 localImpB;
    mulMatTVec(&localImpB, rotB, impulse);
    other->angVel -= pitCross(*(const PitVec2 *)&contact->localPos, localImpB) * other->invInertia;

    notifyCarContact(slot->owner, 1, slot->selfEdge + 8, dmg);
    notifyCarContact(other->owner, 1, slot->otherEdge, dmg);
}

float computePitImpulse(PitSlot *slot, PitVec2 *outImpulse, const PitMat2 *rotA, const PitMat2 *rotB) {
    PitVec2 n, vA, vB, rAPerp, rBPerp, termA, nB, termB, total, relV;
    mulMatVec(&n, *rotA, *(const PitVec2 *)&slot->constraints[slot->selfEdge].normal);

    mulMatPerp(&rAPerp, *rotA, *(const PitVec2 *)&slot->contactOffset);
    vA.x = slot->velocity.x - slot->angVel * rAPerp.x;
    vA.y = slot->velocity.y - slot->angVel * rAPerp.y;

    PitSlot *other = &slot->slots[slot->otherSlot];
    mulMatPerp(&rBPerp, *rotB, *(const PitVec2 *)&other->constraints[slot->otherEdge].point);
    vB.x = other->velocity.x - other->angVel * rBPerp.x;
    vB.y = other->velocity.y - other->angVel * rBPerp.y;

    float kA = -pitCross(*(const PitVec2 *)&slot->contactOffset, *(const PitVec2 *)&slot->constraints[slot->selfEdge].normal) * slot->invInertia;
    mulMatPerp(&termA, *rotA, *(const PitVec2 *)&slot->contactOffset);

    mulMatTVec(&nB, *rotB, n);
    float kB = -pitCross(*(const PitVec2 *)&other->constraints[slot->otherEdge].point, nB) * other->invInertia;
    mulMatPerp(&termB, *rotB, *(const PitVec2 *)&other->constraints[slot->otherEdge].point);

    total.x = kA * termA.x + kB * termB.x;
    total.y = kA * termA.y + kB * termB.y;

    float denom = slot->invMass + other->invMass + pitDot(total, n);
    subVec(&relV, vA, vB);
    float j = (denom == 0.0f) ? 0.0f : (pitDot(relV, n) * -1.5f) / denom;
    outImpulse->x = j * n.x;
    outImpulse->y = j * n.y;
    return j;
}

void applyPitContactCorrection(PitSlot *slot, const PitMat2 *rotA, const PitMat2 *rotB) {
    PitSlot *other = &slot->slots[slot->otherSlot];

    PitVec2 rel;
    PitVec2 nA;
    PitVec2 pB;
    mulMatVec(&pB, *rotB, *(const PitVec2 *)&other->constraints[slot->otherEdge].point);

    rel.x = other->position.x - slot->position.x + pB.x;
    rel.y = other->position.y - slot->position.y + pB.y;

    mulMatVec(&nA, *rotA, *(const PitVec2 *)&slot->constraints[slot->selfEdge].normal);

    float pen = pitDot(nA, rel) + slot->constraints[slot->selfEdge].bias;
    if (pen <= 0.0f)
        return;

    PitVec2 corr(-pen * nA.x, -pen * nA.y);
    corr *= 0.5f;
    other->position.x += corr.x;
    other->position.y += corr.y;
    slot->position.x -= corr.x;
    slot->position.y -= corr.y;
}

void PitSlot::separate(int otherIndex) {
    if (!enabled) return;
    PitSlot *other = &slots[otherIndex];
    if (!other->enabled) return;
    if (motionSnapshot.hint != other->motionSnapshot.hint) {
        CourseInfo *table = reinterpret_cast<const PitCourseDataView *>(course)->data->info;
        if (!hasCollisionPair(table, motionSnapshot.hint, other->motionSnapshot.hint)) return;
    }
    float dx = other->position.x - position.x;
    float dy = other->position.y - position.y;
    if (pairDistSq[otherIndex] < dx * dx + dy * dy) return;

    float pushY = 0.0f, pushX = 0.0f, deepest = 0.0f;
    PitContact *corner = other->contacts;
    for (int j = 0; j < 8; ++j, ++corner) {
        PitContact *from = &contacts[7];
        PitContact *to = contacts;
        float cornerX = corner->position.x, cornerY = corner->position.y;
        float y = 0.0f, x = 0.0f, depth = 0.0f;
        int crossed = 0;
        int i;
        for (i = 0; i < 8; from = to, ++i, ++to) {
            float edgeX = to->position.x - from->position.x, edgeY = to->position.y - from->position.y;
            float offsetX = cornerX - from->position.x, offsetY = cornerY - from->position.y;
            if (edgeX * offsetY - edgeY * offsetX < 0.0f) break;
            if (crossed) continue;
            float before = dx * offsetY - dy * offsetX;
            if (before < 0.0f) continue;
            float nextX = cornerX - to->position.x, nextY = cornerY - to->position.y;
            float after = dx * nextY - dy * nextX;
            if (after > 0.0f) continue;
            float span = before - after;
            float t = span == 0.0f ? 0.0f : before / span;
            x = t * edgeX - offsetX;
            y = t * edgeY - offsetY;
            depth = x * dx + y * dy;
            crossed = 1;
        }
        if (i == 8 && depth > deepest) {
            deepest = depth;
            pushX = x;
            pushY = y;
        }
    }
    if (deepest > 0.0f) {
        pushX *= 0.5f;
        pushY *= 0.5f;
        other->translate(pushX, pushY);
        translate(-pushX, -pushY);
    }
}
