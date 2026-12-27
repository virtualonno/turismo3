#ifndef GT3_CORE_GARAGE_REGURATION_RESULT_H
#define GT3_CORE_GARAGE_REGURATION_RESULT_H

class RegurationResult {
public:
    int flags[7];

    RegurationResult() {
        int i;
        for (i = 6; i >= 0; --i) flags[i] = 0;
    }
    RegurationResult(const RegurationResult &other) {
        int *to = flags;
        int left = 6;
        const int *from;
        for (from = other.flags; left != -1; --left) *to++ = *from++;
    }
    virtual ~RegurationResult() {}
};

#endif
