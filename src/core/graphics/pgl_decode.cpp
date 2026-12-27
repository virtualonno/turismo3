static signed char decoded __attribute__((aligned(4))) = 0;
static unsigned int seed = 0x32277070;

extern "C" {
unsigned int pglNextRandom() {
    seed = (unsigned long)seed * 0x5d588b65U + 1;
    return seed;
}

void pglDecodeMicrocode(unsigned char *bytes, int size) {
    if (!decoded) {
        for (int i = 0; i < size; ++i)
            *bytes++ ^= pglNextRandom();
        decoded = 1;
    }
}
}
