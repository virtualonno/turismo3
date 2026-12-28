#ifndef CORE_RACE_RIGID_BODY_H
#define CORE_RACE_RIGID_BODY_H

#include "core/graphics/flare.h"
#include "core/graphics/model_resource.h"

struct BodyNode {
    BodyNode *next;
    BodyNode() : next(0) {}
    float rotation[3];
    float position[3];
    float motion[6];
    float plane[4];
    short resourceIndex;
    short courseHint;
    unsigned char flags[8];
    bool sampleCourse();
    void clearFlags();
    void draw();
    void rotationMatrix(float *out);
};

struct BodyContact {
    void *context;
    BodyNode *node;
    void *data;
    int result;
};

// Model vertices keep a homogeneous weight and need not be quadword-aligned.
struct PackedVertex {
    long xy, zw;
} __attribute__((packed));

struct BodyResource {
    int vertexCount;
    float scale[3];
    PackedVertex vertices[8];
    float radius, mass, inverseMass;
    float inertia[3], damping;
    ModelResource *model;
};

// The first entry's file offset also marks the end of the entry array.
struct BodyTable {
    unsigned base;
    BodyResource *entries[1];

    void relocate();
};

// Each car owns five planes that bound it for loose bodies.
struct ClipPlane {
    float x, y, z, distance;
};
extern ClipPlane clipVolumes[][5];

struct CarPhysics;

// The car body as loose objects see it: course z grows against the car's y.
struct CarPose {
    float x, y, height;
    float velocityX, velocityY, velocityHeight;
    float yaw, yawRate;
};

struct SceneCar {
    unsigned char carState[0x450];
    CarPhysics *physics;
    CarPose pose;
    int section;
    unsigned char sectionTail[4];
    float front, rear, halfWidth;
    unsigned char carTail[0x4f0 - 0x488];
};

struct BodyScene {
    unsigned char sceneHeader[4];
    int carCount;
    unsigned char countTail[4];
    SceneCar cars[1];
};

float sceneDotProduct(const SceneVector &a, const SceneVector &b);

int applyContact(BodyNode *body, int point, const SceneVector *normal);
void liftFromGround(BodyNode *body, const SceneVector *points, int count);
int pushOutOfVolume(BodyNode *body, int volume, const SceneVector &point, const SceneVector &direction);
int pushOutAlongNormal(BodyNode *body, int volume, const SceneVector &point);
float bounceOffCar(BodyNode *body, int point, int volume, const SceneVector *corner, const SceneCar *car);
void collideWithCars(BodyNode *body, const SceneVector *corners, int count);

#ifdef GT3_RIGID_BODY_OWNER
struct RigidBodyManager {
    BodyNode *pool;
    int capacity;
    BodyNode *active;
    BodyNode *free;
    int highestResource;
    virtual void destroy(int flags) __asm__("destroyBodyLists__FP9BodyListsi");
};
#endif

#endif
