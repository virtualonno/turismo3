#include "core/race/dynamics_conductor.h"
#include "core/system/video_mode.h"
#include <new>
#include "core/system/unit_arena_64.h"

struct RacePairHistory {
    DynamicsConductor *race;
    short times[8][8];
    unsigned char flags[8][8];
};

int normalizeCarGap(DynamicsConductor *race, int first, int second, float *distance);

struct CarContactMatrix {
    DynamicsConductor *conductor;
    unsigned char pad04[132 - 4];
    unsigned char flags[8][8];
};

void bindTimingHistoryConductor(unsigned int param_0, unsigned int param_1) {
    *(unsigned int *)(unsigned char *)(unsigned int)param_0 = param_1;
    return;
}

void resetPairHistory(RacePairHistory *history) {
    int count = history->race->carCount;
    for (int i = 0; i < count; ++i) {
        for (int j = 0; j < count; ++j) {
            history->times[i][j] = 0;
            history->flags[i][j] = 0;
        }
    }
}

void updatePairHistory(RacePairHistory *history) {
    const int kMaxTime = 5 * VideoFrameRate;
    const int kFlagTime = VideoFrameRate;
    int count = history->race->carCount;
    for (int i = 0; i < count; ++i) {
        for (int j = 0; j < count; ++j) {
            if (i == j) continue;
            if (history->race->pairDistance(i, j) > 0.0f) {
                if (history->times[i][j] < kMaxTime) {
                    ++history->times[i][j];
                }
            } else if (history->times[i][j] > 0) {
                --history->times[i][j];
            }
            int flag = history->race->pairFlag(i, j) & 0xf;
            switch (history->flags[i][j]) {
            case 0:
                if (history->flags[j][i] == 0) {
                    if (flag == 4) {
                        history->flags[i][j] = 3;
                    } else if (flag == 5) {
                        history->flags[i][j] = 2;
                    } else if (history->times[i][j] > kFlagTime) {
                        history->flags[i][j] = 1;
                    }
                }
                break;
            case 1:
                if (history->flags[j][i] == 0) {
                    if (flag == 4) {
                        history->flags[i][j] = 3;
                        break;
                    }
                    if (flag == 5) {
                        history->flags[i][j] = 2;
                        break;
                    }
                }
                if (history->times[i][j] == 0) {
                    history->flags[i][j] = 0;
                }
                break;
            case 2:
                if (flag == 3 || flag == 4) {
                    history->flags[i][j] = 3;
                } else if (flag == 0 || flag == 6) {
                    history->flags[i][j] = 1;
                } else if (flag == 1 || flag == 2) {
                    history->flags[j][i] = 2;
                    history->flags[i][j] = 0;
                }
                break;
            case 3:
                if (flag == 1 || flag == 2) {
                    history->flags[j][i] = 2;
                    history->flags[i][j] = 0;
                } else if (flag == 5 || flag == 6) {
                    history->flags[i][j] = 2;
                }
                break;
            }
        }
    }
}

int findWorstCarContact(CarContactMatrix *matrix, int carId, int *outOther) {
    unsigned char best = 0;
    int bestCar = -1;
    int count = matrix->conductor->carCount;
    for (int i = 0; i < count; ++i) {
        if (i == carId) {
            continue;
        }
        unsigned char a = matrix->flags[carId][i];
        unsigned char b = matrix->flags[i][carId];
        if (a < 2 && b < 2) {
            continue;
        }
        float gap;
        int rel = normalizeCarGap(matrix->conductor, carId, i, &gap);
        int score = 0;
        if (rel == 0) {
            if (a == 3) {
                score = 5;
            } else if (b == 3) {
                score = 5;
            } else if (a == 2) {
                score = 4;
            } else if (b == 2) {
                score = 3;
            }
        } else if (rel < 0) {
            score = 2;
        } else {
            score = 1;
        }
        if (score > best) {
            bestCar = i;
            best = static_cast<unsigned char>(score);
        }
    }
    *outOther = bestCar;
    return best;
}

int collectCarContactMask(CarContactMatrix *matrix, int carId, unsigned short options) {
    int mask = 0;
    int count = matrix->conductor->carCount;
    for (int i = 0; i < count; ++i) {
        if (i == carId) {
            continue;
        }
        unsigned char a = matrix->flags[carId][i];
        unsigned char b = matrix->flags[i][carId];
        if (a == 0 && b == 0) {
            continue;
        }
        if ((options & 2) == 0) {
            float gap;
            if (normalizeCarGap(matrix->conductor, carId, i, &gap) != 0) {
                continue;
            }
        }
        if ((options & 1) == 0) {
            if (a == 1) {
                a = 0;
            }
            if (b == 1) {
                b = 0;
            }
        }
        if (a != 0 || b != 0) {
            mask |= (1 << i);
        }
    }
    return mask;
}
