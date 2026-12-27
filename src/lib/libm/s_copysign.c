/* PlayStation 2 Tool Chain 2.0 math library (libm). */
union DoubleBits {
    double d;
    struct {
        unsigned int lo;
        unsigned int hi;
    } w;
};

double copysign(double x, double y)
{
    unsigned int hx, hy;

    do {
        union DoubleBits gh_u;
        gh_u.d = x;
        hx = gh_u.w.hi;
    } while (0);
    do {
        union DoubleBits gh_u;
        gh_u.d = y;
        hy = gh_u.w.hi;
    } while (0);
    do {
        union DoubleBits sh_u;
        sh_u.d = x;
        sh_u.w.hi = (hx & 0x7fffffff) | (hy & 0x80000000);
        x = sh_u.d;
    } while (0);
    return x;
}
