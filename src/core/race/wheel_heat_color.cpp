void wheelHeatColor(int n, unsigned char *r, unsigned char *g, unsigned char *b) {
    if (n >= 64) {
        *r = 252; *g = (127 - n) * 2; *b = 0;
    } else if (n >= 32) {
        *r = 252; *g = (95 - n) * 4; *b = 0;
    } else if (n >= 0) {
        *r = n * 8; *g = 252; *b = 0;
    } else if (n >= -63) {
        *r = 0; *g = 252 - (-n * 4); *b = -n * 4;
    } else {
        *r = *g = *b = 0;
    }
}
