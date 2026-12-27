#ifndef CORE_GARAGE_AWARD_RESULT_H
#define CORE_GARAGE_AWARD_RESULT_H

// Whether a prize has been earned, and the reason code that announces it.
struct AwardResult {
    bool earned : 8;
    signed char reason;

    AwardResult(signed char kind) : earned(0), reason(kind) {}
    AwardResult(const AwardResult &o) : earned(o.earned), reason(o.reason) {}
};

#endif
