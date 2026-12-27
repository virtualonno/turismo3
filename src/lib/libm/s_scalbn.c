/* PlayStation 2 Tool Chain 2.0 math library (libm). */
union DoubleBits {
    double d;
    struct {
        unsigned int lo;
        unsigned int hi;
    } w;
};

double copysign(double x, double y);

static const double
    two54 = 1.80143985094819840000e+16,
    twom54 = 5.55111512312578270212e-17,
    huge = 1.0e+300,
    tiny = 1.0e-300;

double scalbn(double x, int n)
{
    int k, hx, lx;

    do {
        union DoubleBits ew_u;
        ew_u.d = x;
        hx = ew_u.w.hi;
        lx = ew_u.w.lo;
    } while (0);
    k = (hx & 0x7ff00000) >> 20;
    if (k == 0) {
        if ((lx | (hx & 0x7fffffff)) == 0)
            return x;
        x *= two54;
        do {
            union DoubleBits gh_u;
            gh_u.d = x;
            hx = gh_u.w.hi;
        } while (0);
        k = ((hx & 0x7ff00000) >> 20) - 54;
        if (n < -50000)
            return tiny * x;
    }
    if (k == 0x7ff)
        return x + x;
    k = k + n;
    if (k > 0x7fe)
        return huge * copysign(huge, x);
    if (k > 0) {
        do {
            union DoubleBits sh_u;
            sh_u.d = x;
            sh_u.w.hi = (hx & 0x800fffff) | (k << 20);
            x = sh_u.d;
        } while (0);
        return x;
    }
    if (k <= -54) {
        if (n > 50000)
            return huge * copysign(huge, x);
        else
            return tiny * copysign(tiny, x);
    }
    k += 54;
    do {
        union DoubleBits sh_u;
        sh_u.d = x;
        sh_u.w.hi = (hx & 0x800fffff) | (k << 20);
        x = sh_u.d;
    } while (0);
    return x * twom54;
}
