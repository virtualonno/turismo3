#include "ps2_hw.h"
#include "core/graphics/pgl.h"
#include "core/graphics/pgl_matrix.h"
#include "core/race/body_physics_settings.h"
#include "core/race/car_physics.h"
#include "core/race/race_course.h"
#define GT3_RIGID_BODY_OWNER
#include "core/race/rigid_body.h"
#include "core/system/virtual_slot.h"
#include "core/graphics/ee_math.h"
#include <new>
#include "core/system/unit_arena_64.h"
#include "core/system/rtti_runtime.h"

struct BodyLists {
    BodyNode *pool;
    int capacity;
    BodyNode *active;
    BodyNode *free;
    int highestResource;
    const unsigned int *dispatch;
    void reset();
    void recycle(BodyNode *node, BodyNode *previous);
    void draw();
};

float bodyUpVector[3] = {0.0f, 1.0f, 0.0f};
BodyResource defaultBodyResource __attribute__((aligned(8), section(".data"))) = { 0 };
ClipPlane clipVolumes[8][5] = {};
BodyResource **bodyTable;
void *bodyScene;
RaceCourse *bodyCourse;
int testBodyContact(BodyNode *node, void *candidate, void *context, void *data);
void loadBodyTransform(BodyNode *body);
void transformBodyVertices(BodyNode *body, SceneVector *out);

struct BodyPoolHead {
    BodyNode *pool;
    int capacity;
    BodyNode *active;
    BodyNode *free;
};

struct BodyPlacement {
    int resource;
    int reserved;
    float position[3];
    float rotation[3];
};

extern BodyNode *allocRigidBodyNode(unsigned int);
extern int testBodyBounds(float *low, float *high);
extern "C" void prepareBodyScene(BodyLists *);
extern int advanceBody(BodyNode *, float);
float sceneAtan2(float y, float x);
extern "C" void adjustModelProjection(float offset);

// Body vertices are word-aligned, not necessarily quadword-aligned.
static inline long packDirection(const float *v) {
    const PackedVector3 &p = *(const PackedVector3 *)v;
    long lo, hi;
    EE_LDL_LDR_MEM(lo, p);
    EE_LWL_LWR_MEM_HI(hi, p);
    EE_PCPYLD_INPLACE(hi, lo);
    return hi;
}

static inline void storeBodyVector(float *out) {
    long lo, hi;
    VU0_QMFC2_NI(lo, 16);
    EE_PCPYUD(hi, lo, lo);
    PackedVector3 &p = *(PackedVector3 *)out;
    EE_SDL_SDR_MEM(p, lo);
    EE_SWL_SWR_MEM_HI(p, hi);
}

static inline void loadBodyMatrix(BodyNode *body, float *matrix) {
    vu0_vnop();
    VU0_LQC2_4_20_23(matrix[0], matrix[4], matrix[8], matrix[12]);
    VU0_QMTC2_NI(packDirection(body->position), 23);
}

extern "C" void sinCosPair(float, float *, float *);

#define LOAD_VERTEX(v) do { \
    long lo, hi; \
    EE_LDL_LDR_MEM(lo, v); \
    EE_LDL_LDR_MEM_HI(hi, v); \
    EE_PCPYLD_INPLACE(hi, lo); \
    VU0_QMTC2_NI(hi, 16); \
} while (0)

#define TRANSFORM_VERTEX() VU0_TRANSFORM_BODY16()

#define STORE_VECTOR(v) do { \
    long lo, hi; \
    VU0_QMFC2_NI(lo, 16); \
    EE_PCPYUD(hi, lo, lo); \
    EE_SDL_SDR_MEM(v, lo); \
    EE_SWL_SWR_MEM_HI(v, hi); \
} while (0)

static inline void transformBodyVertex(float *out, const PackedVertex &vertex) {
    LOAD_VERTEX(vertex);
    TRANSFORM_VERTEX();
    storeBodyVector(out);
}

// Raise the body until this corner, in world space, rests on the road plane.
#define REST_ON_PLANE(body, x, corner) do { \
    float z = corner[2]; \
    body->position[1] += -(x * body->plane[0] + z * body->plane[2] + body->plane[3]) / body->plane[1] - corner[1]; \
} while (0)

// The inverse rotation, the transpose of vf20..vf23, goes to vf24..vf27.
#define TRANSPOSE_BODY_MATRIX() do { \
    long r0, r1, r2, r3, xy01, zw01, xy23, zw23; \
    VU0_MOVE_20_23_TO_24_27(); \
    VU0_QMFC2_NI(r0, 24); \
    VU0_QMFC2_NI(r1, 25); \
    VU0_QMFC2_NI(r2, 26); \
    VU0_QMFC2_NI(r3, 27); \
    EE_PEXTLW(xy01, r1, r0); \
    EE_PEXTUW(zw01, r1, r0); \
    EE_PEXTLW(xy23, r3, r2); \
    EE_PEXTUW(zw23, r3, r2); \
    EE_PCPYLD(r0, xy23, xy01); \
    EE_PCPYUD(r1, xy01, xy23); \
    EE_PCPYLD(r2, zw23, zw01); \
    EE_PCPYUD(r3, zw01, zw23); \
    VU0_QMTC2_NI(r0, 24); \
    VU0_QMTC2_NI(r1, 25); \
    VU0_QMTC2_NI(r2, 26); \
    VU0_QMTC2_NI(r3, 27); \
} while (0)

struct BodyWall {
    float x, y, z;
    short link;
    unsigned short flags;

    // A closed run of walls links its last corner back to its first.
    BodyWall *next() {
        BodyWall *corner = this + 1;
        if (link < 0) corner += link;
        return corner;
    }
};

static inline float cross(float ax, float az, float bx, float bz) {
    return ax * bz - az * bx;
}

unsigned long long carIsInactive(unsigned);

extern const float carPlaneNormals[6][4];
extern "C" {
extern const unsigned int rigidBodyManagerDispatch[] __asm__("_vt$16RigidBodyManager");
}

static inline float yawMagnitude(float value) {
    __asm__ volatile("abs.s %0, %1" : "=f"(value) : "f"(value) : "memory");
    return value;
}

extern "C" int hasCollisionPair(CourseInfo *table, int a, int b);
void notifyCarContact(CarPhysics *car, int type, int edge, float strength);

bool bodyIsVisible(BodyNode *body);
extern "C" void resolveBodyEdge(BodyNode *body, SceneVector *points, float dx, float dz);

void crossProduct(float *out, const float *a, const float *b) {
    out[0] = a[1] * b[2] - a[2] * b[1];
    out[1] = a[2] * b[0] - a[0] * b[2];
    out[2] = a[0] * b[1] - a[1] * b[0];
}

float sceneDotProduct(const SceneVector &a, const SceneVector &b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

void rotateBodyVector(float *out, const float *v) {
    vu0_vnop();
    VU0_QMTC2_NI(packDirection(v), 16);
    VU0_ROTATE_BODY16_20();
    storeBodyVector(out);
}

void inverseRotateBodyVector(float *out, const float *v) {
    vu0_vnop();
    VU0_QMTC2_NI(packDirection(v), 16);
    VU0_ROTATE_BODY16_24();
    storeBodyVector(out);
}

// Rotation that takes the direction of `from` onto the direction of `to`:
// about their cross product, by the angle whose sine and cosine the products give.
void buildAlignmentRotation(float *out, const float *from, const float *to) {
    float start[3], end[3], axis[3];
    float startScale = EeMath::rsqrt(1.0f, from[0] * from[0] + from[1] * from[1] + from[2] * from[2]);
    float endScale = EeMath::rsqrt(1.0f, to[0] * to[0] + to[1] * to[1] + to[2] * to[2]);
    start[0] = from[0] * startScale;
    start[1] = from[1] * startScale;
    start[2] = from[2] * startScale;
    end[0] = to[0] * endScale;
    end[1] = to[1] * endScale;
    end[2] = to[2] * endScale;

    float cosine = start[0] * end[0] + start[1] * end[1] + start[2] * end[2];
    crossProduct(axis, start, end);
    float sine = EeMath::sqrt(axis[0] * axis[0] + axis[1] * axis[1] + axis[2] * axis[2]);
    float inverse = 1.0f / sine;
    axis[0] *= inverse;
    axis[1] *= inverse;
    axis[2] *= inverse;
    if (sine == 0.0f) {
        // Parallel directions leave no axis. The stray one in the third row is the
        // game's own: it shears the frame of a body placed on level ground.
        out[0] = 1.0f;
        out[1] = 0.0f;
        out[2] = 0.0f;
        out[3] = 0.0f;
        out[4] = 0.0f;
        out[5] = 1.0f;
        out[6] = 0.0f;
        out[7] = 0.0f;
        out[8] = 1.0f;
        out[9] = 0.0f;
        out[10] = 1.0f;
        out[11] = 0.0f;
        out[12] = 0.0f;
        out[13] = 0.0f;
        out[14] = 0.0f;
        out[15] = 1.0f;
    } else {
        // Along the axis, plus the cosine of what is square to it, plus the sine of the turn.
        float along[3][3];
        along[0][0] = axis[0] * axis[0];
        along[0][1] = axis[0] * axis[1];
        along[0][2] = axis[0] * axis[2];
        along[1][0] = axis[1] * axis[0];
        along[1][1] = axis[1] * axis[1];
        along[1][2] = axis[1] * axis[2];
        along[2][0] = axis[2] * axis[0];
        along[2][1] = axis[2] * axis[1];
        along[2][2] = axis[2] * axis[2];
        out[0] = along[0][0] + cosine * (1.0f - along[0][0]) + sine * 0.0f;
        out[1] = along[0][1] + cosine * (0.0f - along[0][1]) + sine * axis[2];
        out[2] = along[0][2] + cosine * (0.0f - along[0][2]) + sine * -axis[1];
        out[4] = along[1][0] + cosine * (0.0f - along[1][0]) + sine * -axis[2];
        out[5] = along[1][1] + cosine * (1.0f - along[1][1]) + sine * 0.0f;
        out[6] = along[1][2] + cosine * (0.0f - along[1][2]) + sine * axis[0];
        out[8] = along[2][0] + cosine * (0.0f - along[2][0]) + sine * axis[1];
        out[9] = along[2][1] + cosine * (0.0f - along[2][1]) + sine * -axis[0];
        out[10] = along[2][2] + cosine * (1.0f - along[2][2]) + sine * 0.0f;
        out[3] = 0.0f;
        out[7] = 0.0f;
        out[11] = 0.0f;
        out[12] = 0.0f;
        out[13] = 0.0f;
        out[14] = 0.0f;
        out[15] = 1.0f;
    }
}

void buildBodyRotation(float *out, float x, float y, float z) {
    float sx, cx, sy, cy, sz, cz;
    sinCosPair(x, &sx, &cx);
    sinCosPair(y, &sy, &cy);
    sinCosPair(z, &sz, &cz);
    float xx = cy * cz;
    float yx = cy * sz;
    out[0] = xx - sx * sz * sy;
    out[1] = -cx * sz;
    out[2] = sy * cz + sx * sz * cy;
    out[3] = 0.0f;
    out[4] = yx + sx * cz * sy;
    out[5] = cx * cz;
    out[6] = sy * sz - sx * cz * cy;
    out[7] = 0.0f;
    out[8] = -cx * sy;
    out[9] = sx;
    out[10] = cx * cy;
    out[11] = 0.0f;
    out[12] = 0.0f;
    out[13] = 0.0f;
    out[14] = 0.0f;
    out[15] = 1.0f;
}

void extractBodyRotation(float *angles, const float *matrix) {
    float sx = matrix[9];
    float cx;
    EE_SQRT_S(cx, 1.0f - sx * sx);
    float cy = matrix[10] / cx;
    float sy = -matrix[8] / cx;
    float sz = -matrix[1] / cx;
    float cz = matrix[5] / cx;
    angles[0] = sceneAtan2(sx, cx);
    angles[1] = sceneAtan2(sy, cy);
    angles[2] = sceneAtan2(sz, cz);
}

void visitBodyContact(void *candidate, BodyContact *contact) {
    if (!contact->result)
        contact->result = testBodyContact(contact->node, candidate, contact->context, contact->data);
}

void placeBody(BodyNode *body, const BodyPlacement *placement) {
    body->resourceIndex = placement->resource;
    body->position[0] = placement->position[0];
    body->position[1] = placement->position[1];
    body->position[2] = placement->position[2];
    body->rotation[0] = placement->rotation[0];
    body->rotation[1] = placement->rotation[1];
    body->rotation[2] = placement->rotation[2];
    body->motion[0] = 0.0f;
    body->motion[1] = 0.0f;
    body->motion[2] = 0.0f;
    body->motion[3] = 0.0f;
    body->motion[4] = 0.0f;
    body->motion[5] = 0.0f;
    body->clearFlags();
    body->flags[0] = 2;
    body->flags[1] = 2;
    body->flags[2] = 2;
    body->courseHint = -1;
    BodyResource *resource = bodyTable[body->resourceIndex];
    body->sampleCourse();

    float up[3] = {0.0f, 1.0f, 0.0f};
    float matrix[16] __attribute__((aligned(16)));
    buildAlignmentRotation(matrix, up, body->plane);
    pglPushMatrix();
    pglLoadIdentity();
    pglMultiplyMatrix(matrix);
    buildBodyRotation(matrix, placement->rotation[0], placement->rotation[1], placement->rotation[2]);
    pglMultiplyMatrix(matrix);
    pglStoreMatrix(matrix);
    pglPopMatrix();
    extractBodyRotation(body->rotation, matrix);

    body->rotationMatrix(matrix);
    loadBodyMatrix(body, matrix);
    float corner[3];
    transformBodyVertex(corner, resource->vertices[0]);
    float x = corner[0];
    REST_ON_PLANE(body, x, corner);
}

void BodyNode::clearFlags() {
    unsigned char *flag = flags + 7;
    for (int i = 7; i >= 0; --i)
        *flag-- = 0;
}

bool BodyNode::sampleCourse() {
    int hint = courseHint;
    int attribute;
    bodyCourse->normal(position, &hint, &attribute, plane);
    courseHint = hint;
    return hint >= 0;
}

int advanceBody(BodyNode *body, float step) {
    // Forest-Ruth splitting: each drift spans half of the two adjacent kicks.
    static const float kickWeight[3] = {1.3512071f, -1.7024144f, 1.3512071f};
    SceneVector points[8], force, torque, start;
    BodyContact contact;
    BodyResource *resource = bodyTable[body->resourceIndex];
    int count = resource->vertexCount;
    force.x = 0.0f;
    force.y = -resource->mass * 9.81f;
    force.z = 0.0f;
    torque.x = 0.0f;
    torque.y = 0.0f;
    torque.z = 0.0f;
    start.x = body->position[0];
    start.y = body->position[1];
    start.z = body->position[2];

    int supports = 0;
    int i;
    for (i = 0; i < count; ++i)
        if (body->flags[i] == 2) ++supports;
    int resting = supports >= 3;
    if (!resting) {
        float wx = body->motion[3], wy = body->motion[4], wz = body->motion[5];
        float ix = resource->scale[0], iy = resource->scale[1], iz = resource->scale[2];
        float sx, cx, sz, cz;
        sinCosPair(body->rotation[0], &sx, &cx);
        sinCosPair(body->rotation[2], &sz, &cz);
        float sec = 1.0f / cx;
        static const float driftWeight[4] = {
            kickWeight[0] * 0.5f, (kickWeight[0] + kickWeight[1]) * 0.5f,
            (kickWeight[0] + kickWeight[1]) * 0.5f, kickWeight[0] * 0.5f,
        };
        float drift = step * driftWeight[0];
        float yawRate = (wx * sz - wy * cz) * sec;
        body->rotation[0] += -(wx * cz + wy * sz) * drift;
        body->rotation[1] += yawRate * drift;
        body->rotation[2] += -(yawRate * sx + wz) * drift;
        for (i = 0; i < 3; ++i) {
            float kick = step * kickWeight[i];
            body->motion[3] += (torque.x + (iy - iz) * wy * wz) * kick / ix;
            body->motion[4] += (torque.y + (iz - ix) * wz * wx) * kick / iy;
            body->motion[5] += (torque.z + (ix - iy) * wx * wy) * kick / iz;
            sinCosPair(body->rotation[0], &sx, &cx);
            sinCosPair(body->rotation[2], &sz, &cz);
            sec = 1.0f / cx;
            wx = body->motion[3];
            wy = body->motion[4];
            wz = body->motion[5];
            drift = step * driftWeight[i + 1];
            yawRate = (wx * sz - wy * cz) * sec;
            body->rotation[0] += -(wx * cz + wy * sz) * drift;
            body->rotation[1] += yawRate * drift;
            body->rotation[2] += -(yawRate * sx + wz) * drift;
        }
        const float turn = 6.2831855f;
        if (body->rotation[0] < 0.0f) body->rotation[0] += turn;
        if (body->rotation[0] >= turn) body->rotation[0] -= turn;
        if (body->rotation[1] < 0.0f) body->rotation[1] += turn;
        if (body->rotation[1] >= turn) body->rotation[1] -= turn;
        if (body->rotation[2] < 0.0f) body->rotation[2] += turn;
        if (body->rotation[2] >= turn) body->rotation[2] -= turn;

        body->position[0] += body->motion[0] * step;
        body->position[1] += body->motion[1] * step;
        body->position[2] += body->motion[2] * step;
        body->motion[0] += force.x * resource->inverseMass * step;
        body->motion[1] += force.y * resource->inverseMass * step;
        body->motion[2] += force.z * resource->inverseMass * step;
        body->motion[3] *= 0.999f;
        body->motion[4] *= 0.999f;
        body->motion[5] *= 0.999f;
        const float limit = 20.0f;
        if (body->motion[3] > limit) body->motion[3] = limit;
        if (body->motion[4] > limit) body->motion[4] = limit;
        if (body->motion[5] > limit) body->motion[5] = limit;
        if (body->motion[3] < -limit) body->motion[3] = -limit;
        if (body->motion[4] < -limit) body->motion[4] = -limit;
        if (body->motion[5] < -limit) body->motion[5] = -limit;
    }
    if (!resting && !body->sampleCourse()) return 0;
    loadBodyTransform(body);
    transformBodyVertices(body, points);
    if (!resting) liftFromGround(body, points, count);
    collideWithCars(body, points, count);
    if (!resting) {
        float x0, x1, z0, z1;
        if (start.x < body->position[0]) {
            x0 = start.x;
            x1 = body->position[0];
        } else {
            x1 = start.x;
            x0 = body->position[0];
        }
        if (start.z < body->position[2]) {
            z0 = start.z;
            z1 = body->position[2];
        } else {
            z1 = start.z;
            z0 = body->position[2];
        }
        contact.context = &start;
        contact.node = body;
        contact.data = points;
        contact.result = 0;
        bodyCourse->traceB((CourseCallback)visitBodyContact, &contact, body->courseHint, x0, z0, x1, z1);
    }
    return 1;
}

void loadBodyTransform(BodyNode *body) {
    float matrix[16] __attribute__((aligned(16)));
    body->rotationMatrix(matrix);
    loadBodyMatrix(body, matrix);
}

// Every corner of the body in world space, through the matrix loadBodyTransform left in vf20..vf23.
void transformBodyVertices(BodyNode *body, SceneVector *out) {
    BodyResource *resource = bodyTable[body->resourceIndex];
    int i = 0;
    int more = resource->vertexCount;
    if (more > 0) {
        int count = resource->vertexCount;
    next:
        LOAD_VERTEX(*(i + resource->vertices));
        TRANSFORM_VERTEX();
        STORE_VECTOR(out[i]);
        more = ++i < count;
        if (more) goto next;
    }
}

// Penalty forces for every corner below the road; the body is lifted by the deepest.
void pushFromGround(BodyNode *body, SceneVector *force, SceneVector *, const SceneVector *points, int count) {
    const BodyResource *resource = bodyTable[body->resourceIndex];
    TRANSPOSE_BODY_MATRIX();
    float deepest = 0.0f;
    for (int i = 0; i < count; ++i) {
        float depth = points[i].x * body->plane[0] + points[i].y * body->plane[1] +
                      points[i].z * body->plane[2] + body->plane[3];
        if (depth < 0.0f) {
            if (depth < deepest) deepest = depth;
            float scale = depth * -10.0f;
            SceneVector push, arm, velocity;
            push.x = body->plane[0] * scale;
            push.y = body->plane[1] * scale;
            push.z = body->plane[2] * scale;
            crossProduct(&arm.x, body->motion + 3, (const float *)&resource->vertices[i]);
            rotateBodyVector(&velocity.x, &arm.x);
            velocity.x += body->motion[0];
            velocity.y += body->motion[1];
            velocity.z += body->motion[2];
            push.x += velocity.x * -0.999f;
            push.y += velocity.y * -0.999f;
            push.z += velocity.z * -0.999f;
            force->x += push.x;
            force->y += push.y;
            force->z += push.z;
        }
    }
    if (deepest != 0.0f) {
        body->position[0] -= deepest * body->plane[0];
        body->position[1] -= deepest * body->plane[1];
        body->position[2] -= deepest * body->plane[2];
    }
}

// Lift the body until its deepest corner touches the road, then bounce that corner.
void liftFromGround(BodyNode *body, const SceneVector *points, int count) {
    float depth = 0.0f;
    int deepest = -1;
    for (int i = 0; i < count; ++i) {
        const SceneVector &point = points[i];
        if (point.x * body->plane[0] + point.y * body->plane[1] + point.z * body->plane[2] + body->plane[3] < 0.0f) {
            float gap = -(point.x * body->plane[0] + point.z * body->plane[2] + body->plane[3]) / body->plane[1] - point.y;
            if (depth < gap) {
                depth = gap;
                deepest = i;
                ++body->flags[i];
            }
        } else {
            body->flags[i] = 0;
        }
    }
    body->position[1] += depth;
    if (deepest >= 0) applyContact(body, deepest, (const SceneVector *)body->plane);
}

// Bounce one corner off a surface with friction; returns zero when already parting.
int applyContact(BodyNode *body, int point, const SceneVector *normal) {
    const BodyResource *resource = bodyTable[body->resourceIndex];
    const float *vertex = (const float *)&resource->vertices[point];
    TRANSPOSE_BODY_MATRIX();
    SceneVector local, arm, velocity, work, turn, tangent;
    inverseRotateBodyVector(&local.x, &normal->x);
    crossProduct(&arm.x, vertex, &local.x);
    turn.x = arm.x / resource->scale[0];
    turn.y = arm.y / resource->scale[1];
    turn.z = arm.z / resource->scale[2];
    crossProduct(&work.x, &turn.x, vertex);
    rotateBodyVector(&work.x, &work.x);
    float resistance = resource->inverseMass + sceneDotProduct(*normal, work);
    crossProduct(&work.x, body->motion + 3, vertex);
    rotateBodyVector(&velocity.x, &work.x);
    velocity.x += body->motion[0];
    velocity.y += body->motion[1];
    velocity.z += body->motion[2];
    float bounce = 0.25f;
    if (velocity.x * velocity.x + velocity.y * velocity.y + velocity.z * velocity.z < 0.9f * 0.9f)
        bounce = 0.0f;
    float impulse = -(bounce + 1.0f) * sceneDotProduct(*normal, velocity) / resistance;
    float change = impulse * resource->inverseMass;
    if (impulse < 0.0f) return 0;
    float along = sceneDotProduct(velocity, *normal);
    tangent.x = velocity.x - along * normal->x;
    tangent.y = velocity.y - along * normal->y;
    tangent.z = velocity.z - along * normal->z;
    float friction = EeMath::rsqrt(change * 0.5f, sceneDotProduct(tangent, tangent));
    if (friction > 1.0f) friction = 1.0f;
    body->motion[0] += normal->x * change - friction * tangent.x;
    body->motion[1] += normal->y * change - friction * tangent.y;
    body->motion[2] += normal->z * change - friction * tangent.z;
    inverseRotateBodyVector(&tangent.x, &tangent.x);
    crossProduct(&work.x, vertex, &tangent.x);
    friction *= resource->mass;
    body->motion[3] += (impulse * arm.x - friction * work.x) / resource->scale[0];
    body->motion[4] += (impulse * arm.y - friction * work.y) / resource->scale[1];
    body->motion[5] += (impulse * arm.z - friction * work.z) / resource->scale[2];
    return 1;
}

// Test a loose body against every active car's five bounding planes and bounce on first corner hit.
void collideWithCars(BodyNode *body, const SceneVector *corners, int count) {
    BodyResource *resource = bodyTable[body->resourceIndex];
    BodyScene *scene = (BodyScene *)bodyScene;
    int carCount = scene->carCount;
    for (int i = 0; i < carCount; ++i) {
        SceneCar *car = &scene->cars[i];
        if (carIsInactive((unsigned)car->physics))
            continue;
        int section = car->section;
        if (section != body->courseHint &&
            !hasCollisionPair((*(CourseData **)bodyCourse)->info, section, body->courseHint))
            continue;
        int face;
        for (face = 0; face < 5; ++face) {
            ClipPlane *plane = &clipVolumes[i][face];
            if (plane->x * body->position[0] + plane->y * body->position[1] + plane->z * body->position[2] +
                    plane->distance > resource->radius)
                break;
        }
        if (face != 5)
            continue;
        for (int p = 0; p < count; ++p) {
            face = 0;
            do {
                ClipPlane *cp = &clipVolumes[i][face];
                if (cp->x * corners[p].x + cp->y * corners[p].y + cp->z * corners[p].z + cp->distance > 0.0f)
                    break;
            } while (++face < 5);
            if (face == 5) {
                float impulse = bounceOffCar(body, p, i, &corners[p], car);
                body->clearFlags();
                notifyCarContact(car->physics, 2, 9, impulse);
                return;
            }
        }
    }
}

// Bounce a corner off the nearest plane of a car; returns the impulse.
float bounceOffCar(BodyNode *body, int point, int volume, const SceneVector *corner, const SceneCar *car) {
    const BodyResource *resource = bodyTable[body->resourceIndex];
    const float *vertex = (const float *)&resource->vertices[point];
    const CarPose *pose = &car->pose;
    SceneVector work, turn, surface, velocity, closing, local, arm;
    work.x = corner->x - pose->x;
    work.y = corner->y - pose->height;
    work.z = corner->z + pose->y;
    surface.x = pose->velocityX + work.z * pose->yawRate;
    surface.y = pose->velocityHeight;
    surface.z = -pose->velocityY - work.x * pose->yawRate;
    crossProduct(&work.x, body->motion + 3, vertex);
    rotateBodyVector(&velocity.x, &work.x);
    velocity.x += body->motion[0];
    velocity.y += body->motion[1];
    velocity.z += body->motion[2];
    closing.x = velocity.x - surface.x;
    closing.y = velocity.y - surface.y;
    closing.z = velocity.z - surface.z;
    int face = pushOutAlongNormal(body, volume, *corner);
    const SceneVector *normal = (const SceneVector *)&clipVolumes[volume][face];
    TRANSPOSE_BODY_MATRIX();
    inverseRotateBodyVector(&local.x, &normal->x);
    crossProduct(&arm.x, vertex, &local.x);
    float inertiaX = resource->scale[0] * 1.5f;
    float inertiaY = resource->scale[1] * 1.5f;
    float inertiaZ = resource->scale[2] * 1.5f;
    turn.x = arm.x / inertiaX;
    turn.y = arm.y / inertiaY;
    turn.z = arm.z / inertiaZ;
    crossProduct(&work.x, &turn.x, vertex);
    rotateBodyVector(&work.x, &work.x);
    float resistance = resource->inverseMass + sceneDotProduct(*normal, work);
    float impulse = sceneDotProduct(*normal, closing) * -1.01f / resistance;
    float change = impulse * resource->inverseMass;
    body->motion[0] += change * normal->x;
    body->motion[1] += change * normal->y;
    body->motion[2] += change * normal->z;
    body->motion[3] += impulse * arm.x / inertiaX;
    body->motion[4] += impulse * arm.y / inertiaY;
    body->motion[5] += impulse * arm.z / inertiaZ;
    return impulse;
}

int pushOutOfVolume(BodyNode *body, int volume, const SceneVector &point, const SceneVector &direction) {
    float nearest = 100000.0f;
    int hit = -1;
    ClipPlane *plane = clipVolumes[volume];
    for (int i = 0; i < 5; ++i, ++plane) {
        float speed = sceneDotProduct(direction, *(const SceneVector *)plane);
        if (speed >= 0.0f) continue;
        float time = (sceneDotProduct(point, *(const SceneVector *)plane) + plane->distance) / speed;
        if (time < nearest) {
            nearest = time;
            hit = i;
        }
    }
    if (hit < 0) return -1;
    body->position[0] -= nearest * direction.x;
    body->position[1] -= nearest * direction.y;
    body->position[2] -= nearest * direction.z;
    return hit;
}

int pushOutAlongNormal(BodyNode *body, int volume, const SceneVector &point) {
    float nearest = 100000.0f;
    int hit = -1;
    ClipPlane *plane = clipVolumes[volume];
    for (int i = 0; i < 5; ++i, ++plane) {
        float depth = -(sceneDotProduct(point, *(const SceneVector *)plane) + plane->distance);
        if (depth < nearest) {
            nearest = depth;
            hit = i;
        }
    }
    if (hit < 0) return -1;
    ClipPlane &face = clipVolumes[volume][hit];
    body->position[0] += nearest * face.x;
    body->position[1] += nearest * face.y;
    body->position[2] += nearest * face.z;
    return hit;
}

int testBodyContact(BodyNode *body, void *candidate, void *context, void *data) {
    BodyWall *wall = (BodyWall *)candidate;
    const SceneVector *start = (const SceneVector *)context;
    if (wall->flags & 2) return 0;
    BodyWall *next = wall->next();
    float px = body->position[0] - wall->x;
    float pz = body->position[2] - wall->z;
    float dx = next->x - wall->x;
    float dz = next->z - wall->z;
    float length = dx * dx + dz * dz;
    float along = (dx * px + dz * pz) / length;
    BodyResource *resource = bodyTable[body->resourceIndex];
    if (along > 0.0f && along < 1.0f) {
        float gapX = along * dx - px;
        float gapZ = along * dz - pz;
        float radius = resource->radius;
        if (gapX * gapX + gapZ * gapZ < radius * radius) {
            float scale = EeMath::rsqrt(radius, length);
            body->position[0] += gapX + dz * scale;
            body->position[2] += gapZ - dx * scale;
            resolveBodyEdge(body, (SceneVector *)data, dx, dz);
            return 1;
        }
    }
    float side = cross(dx, dz, px, pz);
    if (side < 0.0f) return 0;
    float before = cross(dx, dz, start->x - wall->x, start->z - wall->z);
    if (before > 0.0f) return 0;
    SceneVector path;
    path.x = body->position[0] - start->x;
    path.y = body->position[1] - start->y;
    path.z = body->position[2] - start->z;
    if (cross(path.x, path.z, wall->x - body->position[0], wall->z - body->position[2]) < 0.0f) return 0;
    if (cross(path.x, path.z, next->x - body->position[0], next->z - body->position[2]) > 0.0f) return 0;
    float back = side / (side - before);
    body->position[0] -= back * path.x;
    body->position[1] -= back * path.y;
    body->position[2] -= back * path.z;
    resolveBodyEdge(body, (SceneVector *)data, dx, dz);
    return 1;
}

extern "C" void resolveBodyEdge(BodyNode *body, SceneVector *points, float dx, float dz) {
    float inverse = EeMath::rsqrt(1.0f, dx * dx + dz * dz);
    SceneVector normal;
    normal.x = dz * inverse;
    normal.y = 0.0f;
    normal.z = -dx * inverse;
    float minimum = 3.4028234663852886e+38f;
    int count = bodyTable[body->resourceIndex]->vertexCount;
    int index = 0;
    for (int i = 0; i < count; ++i) {
        float dot = normal.x * points[i].x + normal.y * points[i].y + normal.z * points[i].z;
        if (dot < minimum) {
            minimum = dot;
            index = i;
        }
    }
    applyContact(body, index, &normal);
}

void BodyNode::rotationMatrix(float *out) {
    buildBodyRotation(out, rotation[0], rotation[1], rotation[2]);
}

extern "C" void particlePoolNoop(void) {
}

void buildBodyShadow(BodyNode *body, float *out) {
    const float *up = bodyUpVector;
    float dot = sceneDotProduct(*(const SceneVector *)body->plane, *(const SceneVector *)up);
    out[0] = dot - body->plane[0] * up[0];
    out[4] = -body->plane[1] * up[0];
    out[8] = -body->plane[2] * up[0];
    out[12] = -body->plane[3] * up[0];
    out[1] = -body->plane[0] * up[1];
    out[5] = dot - body->plane[1] * up[1];
    out[9] = -body->plane[2] * up[1];
    out[13] = -body->plane[3] * up[1];
    out[2] = -body->plane[0] * up[2];
    out[6] = -body->plane[1] * up[2];
    out[10] = dot - body->plane[2] * up[2];
    out[14] = -body->plane[3] * up[2];
    out[3] = 0.0f;
    out[7] = 0.0f;
    out[11] = 0.0f;
    out[15] = dot;
}

void BodyNode::draw() {
    if (!bodyIsVisible(this)) return;
    float model[16], shadow[16];
    rotationMatrix(model);
    model[12] = position[0];
    model[13] = position[1];
    model[14] = position[2];
    buildBodyShadow(this, shadow);

    pglMatrixMode(1);
    pglPushMatrix();
    adjustModelProjection(0.005f);
    pglMatrixMode(0);
    pglPushMatrix();
    pglMultiplyMatrix(shadow);
    pglMultiplyMatrix(model);
    pglDepthMask(0);
    bodyTable[resourceIndex]->model->draw(1);
    pglDepthMask(1);
    pglMatrixMode(1);
    pglPopMatrix();
    pglMatrixMode(0);
    pglPopMatrix();

    pglPushMatrix();
    pglMultiplyMatrix(model);
    bodyTable[resourceIndex]->model->draw(0);
    pglPopMatrix();
}

bool bodyIsVisible(BodyNode *body) {
    float low[4], high[4];
    float radius = bodyTable[body->resourceIndex]->radius;
    low[0] = body->position[0] - radius;
    low[1] = body->position[1] - radius;
    low[2] = body->position[2] - radius;
    high[0] = body->position[0] + radius;
    high[1] = body->position[1] + radius;
    high[2] = body->position[2] + radius;
    return testBodyBounds(low, high) != 0;
}

// Outward normals of a car's bounding volume: front, left, back, right, top, bottom.
// The sides lean upward a little so that a body in contact is also lifted.
extern const float carPlaneNormals[6][4] = {
    {0.0f, 0.05f, -1.0f, 0.0f},
    {-1.0f, 0.05f, 0.0f, 0.0f},
    {0.0f, 0.05f, 1.0f, 0.0f},
    {1.0f, 0.05f, 0.0f, 0.0f},
    {0.0f, 1.0f, 0.0f, 0.0f},
    {0.0f, -1.0f, 0.0f, 0.0f},
};

BodyLists *constructBodyLists(BodyLists *lists) {
    lists->dispatch = rigidBodyManagerDispatch;
    lists->capacity = 100;
    lists->pool = new BodyNode[100];
    lists->highestResource = 0;
    return lists;
}

void RigidBodyManager::destroy(int flags) {
    *reinterpret_cast<const unsigned int **>(reinterpret_cast<unsigned char *>(this) + 20) = rigidBodyManagerDispatch;
    __builtin_delete(pool);
    if (flags & 1) __builtin_delete(this);
}

void BodyLists::reset() {
    highestResource = -1;
    active = 0;
    free = pool;
    for (int i = 0; i < capacity - 1; ++i)
        pool[i].next = &pool[i] + 1;
    pool[capacity - 1].next = 0;
}

int addBody(BodyLists *list, const BodyPlacement *placement) {
    BodyNode *body = allocRigidBodyNode(reinterpret_cast<unsigned int>(list));
    if (!body) return 0;
    placeBody(body, placement);
    if (list->highestResource < placement->resource)
        list->highestResource = placement->resource;
    return 1;
}

void resetBodyResources(BodyLists *list) {
    BodyResource *defaults = &defaultBodyResource;
    int count = list->highestResource + 1;
    for (int i = 0; i < count; ++i) {
        BodyResource *resource = bodyTable[i];
        resource->scale[0] = defaults->scale[0];
        resource->scale[1] = defaults->scale[1];
        resource->scale[2] = defaults->scale[2];
        resource->mass = defaults->mass;
        resource->inverseMass = 1.0f / defaults->mass;
    }
}

BodyNode *allocRigidBodyNode(unsigned int listAddr) {
    BodyPoolHead *list = reinterpret_cast<BodyPoolHead *>(listAddr);
    BodyNode *node = list->free;
    if (!node) {
        return 0;
    }
    list->free = node->next;
    node->next = list->active;
    list->active = node;
    return node;
}

void BodyLists::recycle(BodyNode *node, BodyNode *previous) {
    if (previous)
        previous->next = node->next;
    else
        active = node->next;
    node->next = free;
    free = node;
}

void updateBodies(BodyLists *list, float step) {
    prepareBodyScene(list);
    BodyNode *previous = 0;
    BodyNode *node = list->active;
    while (node) {
        BodyNode *next = node->next;
        if (!advanceBody(node, step))
            list->recycle(node, previous);
        else
            previous = node;
        node = next;
    }
}

void setBodyUpVector(const float *up) {
    bodyUpVector[0] = up[0];
    bodyUpVector[1] = up[1];
    bodyUpVector[2] = up[2];
}

// Place the planes that bound each active car for this step's body collisions.
extern "C" void prepareBodyScene(BodyLists *) {
    int count = ((BodyScene *)bodyScene)->carCount;
    for (int i = 0; i < count; ++i) {
        SceneCar *car = &((BodyScene *)bodyScene)->cars[i];
        if (carIsInactive((unsigned)car->physics)) continue;
        CarPose *pose = &car->pose;
        float front = car->front;
        float rear = car->rear;
        float side = car->halfWidth;
        pglLoadIdentity();
        float one = 1.0f;
        translateModel(pose->x, pose->height, -pose->y);
#if GT3_EXTENDED_PHYSICS
        // Later than the Japanese build, which uses any yaw as it is: past sixteen turns, start over.
        if (yawMagnitude(pose->yaw) > 100.530968f) pose->yaw = 0.0f;
#endif
        gt2k_menu::setCameraParamFloat(pose->yaw * 57.295776f);
        // One point on each plane, in the car's frame.
        float corners[6][4] = {
            {side, one, -front, one},
            {-side, one, -front, one},
            {-side, one, rear, one},
            {side, one, rear, one},
            {0.0f, one, 0.0f, one},
            {0.0f, 0.0f, 0.0f, one},
        };
        float world[6][4];
        int j;
        for (j = 0; j < 6; ++j)
            projectParticle(world[j], corners[j]);
        for (j = 0; j < 5; ++j) {
            ClipPlane *plane = &clipVolumes[i][j];
            projectParticle(&plane->x, carPlaneNormals[j]);
            plane->distance = -sceneDotProduct(*(const SceneVector *)plane, *(const SceneVector *)world[j]);
        }
    }
}

void BodyLists::draw() {
    for (BodyNode *node = active; node; node = node->next)
        node->draw();
}

float *getBodyUpVector() {
    return bodyUpVector;
}

ModelResource *getBodyModel(int resource) { return bodyTable[resource]->model; }

BodyResource *getBodyResource(int resource) { return bodyTable[resource]; }

void setBodyTable(BodyResource **table) { bodyTable = table; }

void *getBodyScene() { return bodyScene; }

void setBodyScene(void *scene) { bodyScene = scene; }

RaceCourse *getBodyCourse() { return bodyCourse; }

void setBodyCourse(RaceCourse *course) { bodyCourse = course; }
