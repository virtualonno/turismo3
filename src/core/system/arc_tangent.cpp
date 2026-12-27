/* Single-precision arc tangent of a quotient, for the EE. */
extern "C" float arcTangent(float x);

/* Folds the quotient into [0, 1], then undoes each fold on the angle. */
float sceneAtan2(float y, float x) {
    enum { SWAPPED = 1, X_NEGATED = 2, Y_NEGATED = 4 };
    int folds = 0;
    float angle = 0.0f;
    float t = x + y;
    if (t == 0.0f) return angle;
    if (y < 0.0f) {
        y = -y;
        folds |= Y_NEGATED;
    }
    if (x < 0.0f) {
        x = -x;
        folds |= X_NEGATED;
    }
    if (y < x) {
        angle = y / x;
    } else {
        folds |= SWAPPED;
        angle = x / y;
    }
    angle = arcTangent(angle);
    t = 1.5707964f;
    if (folds & SWAPPED) angle = t - angle;
    t = 3.1415927f;
    if (folds & X_NEGATED) angle = t - angle;
    if (folds & Y_NEGATED) angle = -angle;
    return angle;
}
