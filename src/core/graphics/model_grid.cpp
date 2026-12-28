#include "core/graphics/model_grid.h"
#include "core/race/race_course.h"
#include "core/graphics/ee_math.h"
#include "core/graphics/float_limits.h"
#include <float.h>

enum { beforeGrid = -2147483647, afterGrid = 2147483646 };

#define REBASE_CELL(ptr) do { (ptr) += delta; } while (0)

// Width and height count boundaries, not the intervals between them.
void relocateModelGrid(ModelGrid *grid, int delta) {
    int height = grid->height, width = grid->width;
    grid->cells = (char **)((char *)grid->cells + delta);
    char **cell = grid->cells;
    for (int y = 1; y < height; ++y) {
        for (int x = 1; x < width; ++x, ++cell) {
            REBASE_CELL(*cell);
        }
    }
}

#undef REBASE_CELL

int modelGridInterval(const float *bounds, int count, float value) {
    int lo = 0, hi = count - 1;
    if (value < bounds[0]) return beforeGrid;
    if (value >= bounds[hi]) return afterGrid;
    while (lo < hi) {
        int mid = (lo + hi) >> 1;
        if (value < bounds[mid]) hi = mid;
        else lo = mid + 1;
    }
    return lo - 1;
}

void *ModelGrid::cell(int x, int y) const {
    return cells[(width - 1) * y + x];
}

void *ModelGrid::lookup(float x, float y) {
    int column = modelGridInterval(boundaries, width, x);
    int row = modelGridInterval(boundaries + width, height, y);
    if (column == beforeGrid || column == afterGrid || row == beforeGrid || row == afterGrid)
        return 0;
    return cells[(width - 1) * row + column];
}

int ModelGrid::clampColumn(int column) const {
    int last = width - 2;
    if (column < 0) return 0;
    return last < column ? last : column;
}

int ModelGrid::clampRow(int row) const {
    int last = height - 2;
    if (row < 0) return 0;
    return last < row ? last : row;
}

int ModelGridTriangle::contains(const ModelGridVertex *vertices, float x, float z) const {
    const ModelGridVertex &a = vertices[indices[0]];
    const ModelGridVertex &b = vertices[indices[1]];
    const ModelGridVertex &c = vertices[indices[2]];
    float ax = a.x - x, az = a.z - z;
    float bx = b.x - x, bz = b.z - z;
    float cx = c.x - x, cz = c.z - z;
    float ab = ax * bz - bx * az;
    float bc = bx * cz - cx * bz;
    float ca = cx * az - ax * cz;
    return (ab <= 0.0f && bc <= 0.0f && ca <= 0.0f) ||
           (ab >= 0.0f && bc >= 0.0f && ca >= 0.0f);
}

// Interpolates the plane of the triangle and keeps the result between its
// lowest and highest corner.
float ModelGridTriangle::height(const ModelGridVertex *vertices, float x, float z) const {
    const ModelGridVertex &a = vertices[indices[0]];
    const ModelGridVertex &b = vertices[indices[1]];
    const ModelGridVertex &c = vertices[indices[2]];
    float ax = a.x, ay = a.y, az = a.z;
    float bx = b.x, by = b.y, bz = b.z;
    float cx = c.x, cy = c.y, cz = c.z;
    float low = minimum(ay, by), high = maximum(ay, by);
    low = minimum(cy, low);
    high = maximum(cy, high);
    bx -= ax; bz -= az;
    cx -= ax; cz -= az;
    float determinant = bx * cz - cx * bz;
    ax -= x; az -= z;
    by -= ay; cy -= ay;
    float y;
    if (determinant != 0.0f) {
        y = (ay * determinant + by * (cx * az - ax * cz) + cy * (ax * bz - bx * az)) / determinant;
    } else {
        y = low;
    }
    return minimum(maximum(y, low), high);
}

int ModelIndices::contains(int index) const {
    const unsigned short *p = values;
    for (int left = count; left > 0; --left)
        if (*p++ == index)
            return 1;
    return 0;
}

// Blends the surface scales of the corners by the barycentric weights of the
// query point and keeps each between its corner extremes.
void CourseSection::sampleScale(CourseQuery *query, const ModelGridTriangle *triangle, float) const {
    const ModelGridVertex &a = vertices[triangle->indices[0]];
    const ModelGridVertex &b = vertices[triangle->indices[1]];
    const ModelGridVertex &c = vertices[triangle->indices[2]];
    float ax = a.x, bx = b.x, cx = c.x;
    float az = a.z, bz = b.z, cz = c.z;
    float x = query->x, z = query->z;
    float area = ax * bz - bx * az + bx * cz - cx * bz + cx * az - ax * cz;
    float weightA = (bx * cz - cx * bz + x * (bz - cz) + z * (cx - bx)) / area;
    float weightB = (cx * az - ax * cz + x * (cz - az) + z * (ax - cx)) / area;
    float weightC = (ax * bz - bx * az + x * (az - bz) + z * (bx - ax)) / area;
    float uA = a.scale.u / 65535.0f, uB = b.scale.u / 65535.0f, uC = c.scale.u / 65535.0f;
    float uValue = weightA * uA + weightB * uB + weightC * uC;
    float uLow = minimum(minimum(uA, uB), uC);
    float uHigh = maximum(maximum(uA, uB), uC);
    query->scale[0] = minimum(maximum(uValue, uLow), uHigh);
    float vA = a.scale.v / 65535.0f, vB = b.scale.v / 65535.0f, vC = c.scale.v / 65535.0f;
    float vValue = weightA * vA + weightB * vB + weightC * vC;
    float vLow = minimum(minimum(vA, vB), vC);
    float vHigh = maximum(maximum(vA, vB), vC);
    query->indices[0] = a.scale.u;
    query->indices[1] = a.scale.v;
    query->scale[1] = minimum(maximum(vValue, vLow), vHigh);
}

struct CourseInfoImage : CourseInfo {};

void relocateCourseInfo(CourseInfoImage *course) {
    int delta = (unsigned)course - course->header[1];
    course->header[1] = (unsigned)course;
    if (!delta) return;
    course->markers = (CourseMarker *)((char *)course->markers + delta);
    course->grid = (CourseVector *)((char *)course->grid + delta);
    course->sections = (CourseSection *)((char *)course->sections + delta);
    // Two tables followed by the two spatial grids.
    course->walls = (CourseWall *)((char *)course->walls + delta);
    course->gates = (CourseGate *)((char *)course->gates + delta);
    course->surfaceGrid = (ModelGrid *)((char *)course->surfaceGrid + delta);
    course->wallGrid = (ModelGrid *)((char *)course->wallGrid + delta);
    if (course->placementCount)
        course->placements = (CoursePlacement *)((char *)course->placements + delta);
    if (course->lightCount) course->lights = (CourseLight *)((char *)course->lights + delta);
    relocateModelGrid(course->surfaceGrid, delta);
    relocateModelGrid(course->wallGrid, delta);
    unsigned count = course->sectionCount;
    for (unsigned i = 0; i < count; ++i) {
        unsigned *section = (unsigned *)(i * sizeof(CourseSection) + (unsigned)course->sections);
        section[1] += delta;
        section[2] += delta;
        section[4] += delta;
    }
}

int CourseInfo::project(CourseQuery *query) {
    int hint = query->hint;
    query->distance = 0.0f;
    if ((unsigned)hint >= sectionCount) {
        for (int i = 0; i < (int)sectionCount; ++i)
            if (ModelSet::projectSection(this, query, i)) return 1;
    } else {
        if (ModelSet::projectSection(this, query, hint)) return 1;
        for (int i = 0; i < sections[hint].count; ++i)
            if (ModelSet::projectSection(this, query, sections[hint].links[i])) return 1;
    }
    return 0;
}

namespace ModelSet {

int projectSection(CourseInfo *course, CourseQuery *query, int section) {
    for (int i = 0; i < course->sections[section].gateCount; ++i) {
        unsigned short *indices = course->sections[section].gates;
        unsigned index = indices[i];
        CourseGate *gates = course->gates;
        CourseGate &a = gates[index];
        float x = query->x, z = query->z;
        float start = a.normalX * x + a.normalZ * z + a.offset;
        if (start > 0.0f) continue;
        if (++index == course->gateCount) {
            if (!course->isClosedLoop) continue;
            index = 0;
        }
        CourseGate &b = gates[index];
        float end = b.normalX * x + b.normalZ * z + b.offset;
        if (end < 0.0f) continue;
        if ((b.leftX - a.leftX) * (z - a.leftZ) - (b.leftZ - a.leftZ) * (x - a.leftX) < 0.0f) continue;
        if ((b.rightX - a.rightX) * (z - a.rightZ) - (b.rightZ - a.rightZ) * (x - a.rightX) > 0.0f) continue;
        float from = a.distance, to = b.distance;
        if (to < from) to += course->length;
        query->distance = from + (to - from) * start / (start - end);
        if (query->distance >= course->length) query->distance -= course->length;
        return 1;
    }
    return 0;
}

} // namespace ModelSet

// Finds the highest surface at the query position among the hinted section
// and its neighbors, and its plane.
int CourseInfo::intersect(CourseQuery *query) {
    float x = query->x, z = query->z;
    const CourseGridCell *cell = (const CourseGridCell *)surfaceGrid->lookup(x, z);
    if (!cell) return 0;
    const ModelIndices *neighbors = 0;
    int hint = query->hint;
    query->hint = -1;
    if (hint >= 0) neighbors = (const ModelIndices *)&sections[hint].count;
    const ModelGridTriangle *hit = 0;
    const ModelGridVertex *hitVertices = 0;
    int hitSection = -1;
    float height = -FLT_MAX;
    for (; cell->length(); cell = cell->next()) {
        int index = cell->section;
        const unsigned short *indices = cell->indices;
        if (index != hint && neighbors && !neighbors->contains(index)) continue;
        const CourseSection *section = &sections[index];
        const ModelGridTriangle *best = 0;
        const ModelGridVertex *bestVertices = 0;
        float top = -FLT_MAX;
        for (int left = cell->length(); left--; ++indices) {
            const ModelGridTriangle *triangle = &section->triangles[*indices];
            if (triangle->contains(section->vertices, x, z)) {
                float y = triangle->height(section->vertices, x, z);
                if (y > top) {
                    top = y;
                    best = triangle;
                    bestVertices = section->vertices;
                }
            }
        }
        if (best && !(top < height)) {
            height = top;
            hitSection = index;
            hit = best;
            hitVertices = bestVertices;
        }
    }
    if (!hit) return 0;
    query->y = height;
    query->hint = hitSection;
    query->attribute = hit->attribute.value;
    query->secondary = hit->secondary.value;
    sections[hitSection].sampleScale(query, hit, length);
    query->triangle = hit;
    query->vertices = hitVertices;
    const ModelGridVertex &a = hitVertices[hit->indices[0]];
    const ModelGridVertex &b = hitVertices[hit->indices[1]];
    const ModelGridVertex &c = hitVertices[hit->indices[2]];
    float ax = a.x, ay = a.y, az = a.z;
    float bx = b.x - ax, by = b.y - ay, bz = b.z - az;
    float cx = c.x - ax, cy = c.y - ay, cz = c.z - az;
    float nx = by * cz - bz * cy;
    float ny = bz * cx - bx * cz;
    float nz = bx * cy - by * cx;
    float scale = EeMath::rsqrt(1.0f, nx * nx + ny * ny + nz * nz);
    nx *= scale;
    ny *= scale;
    nz *= scale;
    query->plane[0] = nx;
    query->plane[1] = ny;
    query->plane[2] = nz;
    query->plane[3] = -(nx * ax + ny * ay + nz * az);
    return 1;
}

// Wheels that share a grid cell are tested together against its triangles.
void CourseInfo::sampleWheels(CourseContact *contacts) {
    const CourseGridCell *cells[4];
    CourseContact *targets[4];
    const ModelIndices *neighbors = 0;
    int hint = contacts->hint;
    if (hint >= 0) neighbors = (const ModelIndices *)&sections[hint].count;
    int i, n;
    for (n = 0; n < 4; ++n) {
        contacts[n].height = -FLT_MAX;
        contacts[n].hint = -1;
        cells[n] = (const CourseGridCell *)surfaceGrid->lookup(contacts[n].x, contacts[n].z);
    }
    for (i = 0; i < 4; ++i) {
        const CourseGridCell *cell = cells[i];
        if (!cell) continue;
        int targetCount = 0;
        for (n = 0; n < 4; ++n) {
            if (cells[n] == cell) {
                targets[targetCount++] = &contacts[n];
                cells[n] = 0;
            }
        }
        for (; cell->length(); cell = cell->next()) {
            int index = cell->section;
            if (index != hint && neighbors && !neighbors->contains(index)) continue;
            const CourseSection *section = &sections[index];
            const unsigned short *indices = cell->indices;
            for (n = cell->length(); n--; ++indices) {
                const ModelGridTriangle *triangle = &section->triangles[*indices];
                const ModelGridVertex &a = section->vertices[triangle->indices[0]];
                const ModelGridVertex &b = section->vertices[triangle->indices[1]];
                const ModelGridVertex &c = section->vertices[triangle->indices[2]];
                float ax = a.x, az = a.z;
                float bx = b.x - ax, bz = b.z - az;
                float cx = c.x - ax, cz = c.z - az;
                float inverse = 1.0f / (bx * cz - cx * bz);
                for (int k = 0; k < targetCount; ++k) {
                    CourseContact *contact = targets[k];
                    float x = contact->x - ax, z = contact->z - az;
                    float s = (x * cz - cx * z) * inverse;
                    float t = (bx * z - x * bz) * inverse;
                    if (s > 0.0f && t > 0.0f && s + t < 1.0f) {
                        float height = (b.y - a.y) * s + (c.y - a.y) * t + a.y;
                        if (height > contact->height) {
                            contact->height = height;
                            contact->hint = index;
                            float uA = a.scale.u / 65535.0f, uB = b.scale.u / 65535.0f, uC = c.scale.u / 65535.0f;
                            contact->scale[0] = (uB - uA) * s + (uC - uA) * t + uA;
                            float vA = a.scale.v / 65535.0f, vB = b.scale.v / 65535.0f, vC = c.scale.v / 65535.0f;
                            contact->scale[1] = (vB - vA) * s + (vC - vA) * t + vA;
                            float px = a.x, py = a.y, pz = a.z;
                            float by = b.y - py, cy = c.y - py;
                            float slopeX = (cz * by - bz * cy) * inverse;
                            float slopeZ = (bx * cy - cx * by) * inverse;
                            contact->plane[0] = slopeX;
                            contact->plane[2] = slopeZ;
                            contact->plane[3] = -(slopeX * px + slopeZ * pz - py);
                            contact->indices[0] = a.scale.u;
                            contact->indices[1] = a.scale.v;
                            contact->attribute = triangle->attribute.code;
                            contact->secondary = triangle->secondary.code;
                        }
                    }
                }
            }
        }
    }
    for (i = 0; i < 4; ++i) {
        CourseContact *contact = &contacts[i];
        contact->y = contact->height;
        contact->missed = contact->hint < 0;
        contact->reserved = 0;
        float scale = EeMath::rsqrt(-1.0f, contact->plane[0] * contact->plane[0] + 1.0f +
                                    contact->plane[2] * contact->plane[2]);
        contact->plane[0] *= scale;
        contact->plane[2] *= scale;
        contact->plane[3] *= scale;
        contact->plane[1] = -scale;
    }
}

static const float traceMargin = 8.0f;

// Hands every surface triangle near the box to the callback.
int CourseInfo::traceA(CourseCallback callback, void *context, int hint,
                       float minX, float minZ, float maxX, float maxZ) {
    const ModelIndices *neighbors = 0;
    if (hint >= 0) neighbors = (const ModelIndices *)&sections[hint].count;
    minX = minX - traceMargin;
    float nearZ = minZ - traceMargin;
    float farX = maxX + traceMargin;
    float farZ = maxZ + traceMargin;
    int left = modelGridInterval(surfaceGrid->boundaries, surfaceGrid->width, minX);
    int top = modelGridInterval(surfaceGrid->boundaries + surfaceGrid->width, surfaceGrid->height, nearZ);
    int right = modelGridInterval(surfaceGrid->boundaries, surfaceGrid->width, farX);
    int bottom = modelGridInterval(surfaceGrid->boundaries + surfaceGrid->width, surfaceGrid->height, farZ);
    left = surfaceGrid->clampColumn(left);
    int first = surfaceGrid->clampRow(top);
    right = surfaceGrid->clampColumn(right);
    bottom = surfaceGrid->clampRow(bottom);
    for (int y = first; y <= bottom; ++y) {
        for (int x = left; x <= right; ++x) {
            const CourseGridCell *cell = (const CourseGridCell *)surfaceGrid->cell(x, y);
            if (!cell) continue;
            for (; cell->length(); cell = cell->next()) {
                int index = cell->section;
                if (index != hint && neighbors && !neighbors->contains(index)) continue;
                const CourseSection *section = &sections[index];
                const unsigned short *indices = cell->indices;
                for (int left = cell->length(); left--; ++indices)
                    ((CourseSurfaceCallback)callback)(&section->triangles[*indices], section->vertices, context);
            }
        }
    }
}

// Hands every wall near the box to the callback.
int CourseInfo::traceB(CourseCallback callback, void *context, int hint,
                       float minX, float minZ, float maxX, float maxZ) {
    const ModelIndices *neighbors = 0;
    if (hint >= 0) neighbors = (const ModelIndices *)&sections[hint].count;
    minX = minX - traceMargin;
    float nearZ = minZ - traceMargin;
    float farX = maxX + traceMargin;
    float farZ = maxZ + traceMargin;
    int left = modelGridInterval(wallGrid->boundaries, wallGrid->width, minX);
    int top = modelGridInterval(wallGrid->boundaries + wallGrid->width, wallGrid->height, nearZ);
    int right = modelGridInterval(wallGrid->boundaries, wallGrid->width, farX);
    int bottom = modelGridInterval(wallGrid->boundaries + wallGrid->width, wallGrid->height, farZ);
    left = wallGrid->clampColumn(left);
    int first = wallGrid->clampRow(top);
    right = wallGrid->clampColumn(right);
    bottom = wallGrid->clampRow(bottom);
    for (int y = first; y <= bottom; ++y) {
        for (int x = left; x <= right; ++x) {
            const CourseGridCell *cell = (const CourseGridCell *)wallGrid->cell(x, y);
            for (; cell->length(); cell = cell->next()) {
                int index = cell->section;
                if (index != hint && neighbors && !neighbors->contains(index)) continue;
                const unsigned short *indices = cell->indices;
                for (int left = cell->length(); left--; ++indices)
                    ((CourseWallCallback)callback)(&walls[*indices], context);
            }
        }
    }
}

int CourseInfo::countMarkers(int group) {
    int count = 0;
    for (int i = 0; i < markerCount; ++i) {
        CourseMarker *marker = markers + i;
        if (marker->group == group && marker->type == 2) {
            ++count;
        }
    }
    return count;
}

float CourseInfo::markerDistance(int index, int group) {
    int count = 0;
    for (int i = 0; i < markerCount; ++i) {
        CourseMarker *marker = &markers[i];
        if (marker->group == group && marker->type == 2) {
            if (count == index) {
                return marker->distance;
            }
            ++count;
        }
    }
    return 0.0f;
}

extern "C" int hasCollisionPair(CourseInfo *table, int a, int b) {
    int count = table->sections[a].count;
    unsigned short *pair = table->sections[a].links;
    for (int i = 0; i < count; ++i)
        if (*pair++ == b)
            return 1;
    return 0;
}
