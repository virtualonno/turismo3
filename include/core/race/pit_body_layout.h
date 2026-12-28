#ifndef CORE_RACE_PIT_BODY_LAYOUT_H
#define CORE_RACE_PIT_BODY_LAYOUT_H

struct CarPhysics;
struct CoursePosition;
struct RaceCourse;

struct PitPosition {
    float x, y;

    PitPosition &operator+=(const PitPosition &other) {
        x += other.x;
        y += other.y;
        return *this;
    }
    PitPosition &operator-=(const PitPosition &other) {
        x -= other.x;
        y -= other.y;
        return *this;
    }
};

struct PitContact {
    PitPosition localPos;
    PitPosition localDir;
    PitPosition position, next;
    int flags;
    int hit;
    float hitTime;
    const CoursePosition *wall;
    PitPosition wallNormal;
    unsigned char wallNormalPad[4];
    int otherSlot;
    int otherEdge;
    PitContact() {}
};

struct PitConstraint {
    PitPosition point;
    PitPosition endPoint;
    PitPosition normal;
    float bias;
    void *ground;
    int hit;
    float hitTime;
    const CoursePosition *wall;
    PitConstraint() {}
};

struct PitMotion {
    float position[3], velocity[3], heading, yawRate;
    int hint;
};

struct PitSlot {
    float invMass;
    float invInertia;
    PitContact contacts[8];
    PitConstraint constraints[8];
    float radius;
    float startHeight;
    PitPosition position;
    float positionZ;
    float angle;
    float endHeight;
    PitPosition next;
    float nextZ;
    float nextAngle;
    PitPosition delta;
    unsigned char deltaTail[8];
    PitPosition velocity;
    float velocityZ;
    float angVel;
    PitPosition lower, upper, extent;
    int initialized;
    int hasCarHit;
    int hasWallHit;
    int hasGroundHit;
    float hitTime;
    int checkHeight;
    float scale;
    int selfEdge;
    int otherSlot;
    int otherEdge;
    PitPosition contactOffset;
    int wallEdge;
    PitPosition wallPoint;
    const CoursePosition *wall;
    int groundEdge;
    int enabled;
    bool hitFront, hitRear;

    void resetMotion();
    void advanceContacts();
    void updateBounds();
    void translate(float x, float y);
    bool hitTrack, hitCar;
    int aboveLimit;
    float damage;
    int slotIndex;
    CarPhysics *owner;
    PitMotion motionSnapshot;
    RaceCourse *course;
    float bodyFront;
    float bodyRear;
    float bodyHalfWidth;
    float mass;
    float yawInertia;
    float marginX;
    float marginY;
    PitSlot *slots;
    unsigned char slotListTail[0x4bc - 0x49c];
    float pairDistSq[8];
    float spinScale;
    int impactTimer;
    float impactPeak;
    int shakeTimer;
    float shakePeak;

    void checkHeightLimit(float height);
    int detectCollision(int otherIndex);
    void separate(int otherIndex);

    PitSlot();
    int busy();
    int active();
};

#endif
