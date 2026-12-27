#ifndef CORE_GRAPHICS_PRIZE_MATRIX_H
#define CORE_GRAPHICS_PRIZE_MATRIX_H

struct PrizeMatrix {
    union { float data[16]; unsigned words[16]; };
    PrizeMatrix &operator=(const PrizeMatrix &source);
    void blend(float wa, const PrizeMatrix &a, float wb, const PrizeMatrix &b);
    int apply(float height, int vertical);
    void diagonal(float value);
    void setDiagonal(float value);
    void initDiagonal(float value) { diagonal(value); }
};

inline void PrizeMatrix::setDiagonal(float value) {
    data[0] = value;
    data[4] = 0.0f;
    data[8] = 0.0f;
    data[12] = 0.0f;
    data[1] = 0.0f;
    data[5] = value;
    data[9] = 0.0f;
    data[13] = 0.0f;
    data[2] = 0.0f;
    data[6] = 0.0f;
    data[10] = value;
    data[14] = 0.0f;
    data[3] = 0.0f;
    data[7] = 0.0f;
    data[11] = 0.0f;
    data[15] = value;
}

#ifdef PRIZE_MATRIX_OWNER
inline void PrizeMatrix::diagonal(float value) {
    setDiagonal(value);
}
#endif

struct PrizeModelSetContext {
    PrizeMatrix first, second;
    float frame;

    void copy(const PrizeModelSetContext &source);
    void applyFirst();
    void applySecond();

    PrizeModelSetContext() {
        first.initDiagonal(1.0f);
        second.initDiagonal(1.0f);
        frame = 0;
    }
    virtual ~PrizeModelSetContext() {}
};

#endif
