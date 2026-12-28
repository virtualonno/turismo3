#ifndef CORE_GRAPHICS_MODEL_GRID_H
#define CORE_GRAPHICS_MODEL_GRID_H

struct CourseInfo;
struct CourseQuery;

struct ModelGrid {
    char **cells;
    short width, height;
    float boundaries[1];

    void *cell(int x, int y) const;
    void *lookup(float x, float y);
    int clampColumn(int column) const;
    int clampRow(int row) const;
};

/* A cell lists the triangles or walls it touches, grouped by course section.
   A group with no indices ends the list. */
struct CourseGridCell {
    unsigned short count, section;
    unsigned short indices[1];

    int length() const { return count; }
    int size() const { return count * 2 + 4; }
    const CourseGridCell *next() const {
        return (const CourseGridCell *)((const char *)this + size());
    }
};

struct ModelIndices {
    unsigned short count;
    unsigned short values[1];

    int contains(int index) const;
};

struct ModelGridVertex {
    float x, y, z;
    union {
        struct { unsigned short u, v; } scale;
        unsigned int packedScale;
    };
};

struct ModelGridTriangle {
    unsigned short indices[3];
    unsigned short indexPad;
    union Attribute {
        unsigned short value;
        unsigned char code;
        unsigned int packed;
    } attribute, secondary;

    int contains(const ModelGridVertex *vertices, float x, float z) const;
    float height(const ModelGridVertex *vertices, float x, float z) const;
};

namespace ModelSet {
int projectSection(CourseInfo *course, CourseQuery *query, int section);
}

#endif
