namespace pdistd {

float fmodfWrap(float x, float y, bool positive) {
    int q = (int)(x / y);
    float r = x - (float)q * y;
    if (positive && x < 0.0f) {
        r += y;
    }
    return r;
}

} // namespace pdistd
