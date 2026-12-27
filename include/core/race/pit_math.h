#ifndef CORE_RACE_PIT_MATH_H
#define CORE_RACE_PIT_MATH_H

struct PitVec2 {
    float x, y;
    PitVec2() {}
    PitVec2(float a, float b) : x(a), y(b) {}
    PitVec2 &operator+=(const PitVec2 &o) { x += o.x; y += o.y; return *this; }
    PitVec2 &operator-=(const PitVec2 &o) { x -= o.x; y -= o.y; return *this; }
    PitVec2 &operator*=(float s) { x *= s; y *= s; return *this; }
};

struct PitMat2 {
    PitVec2 row0, row1;
};

static inline void mulMatVec(PitVec2 *out, const PitMat2 &m, const PitVec2 &v) {
    out->x = m.row0.x * v.x + m.row0.y * v.y;
    out->y = m.row1.x * v.x + m.row1.y * v.y;
}

static inline void mulMatTVec(PitVec2 *out, const PitMat2 &m, const PitVec2 &v) {
    out->x = m.row0.x * v.x + m.row1.x * v.y;
    out->y = m.row0.y * v.x + m.row1.y * v.y;
}

static inline void mulMatPerp(PitVec2 *out, const PitMat2 &m, const PitVec2 &v) {
    out->x = m.row0.x * v.y + m.row0.y * (-v.x);
    out->y = m.row1.x * v.y + m.row1.y * (-v.x);
}

static inline float pitCross(const PitVec2 &a, const PitVec2 &b) {
    return a.x * b.y - a.y * b.x;
}

static inline float pitDot(const PitVec2 &a, const PitVec2 &b) {
    return a.x * b.x + a.y * b.y;
}

static inline void subVec(PitVec2 *out, const PitVec2 &a, const PitVec2 &b) {
    out->x = a.x - b.x;
    out->y = a.y - b.y;
}

#endif
