namespace pdistd {

float expf(float x);
float logf(float x);

float powf(float x, float y) {
    return expf(y * logf(x));
}

} // namespace pdistd
