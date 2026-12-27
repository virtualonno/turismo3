/* @(#)w_sqrt.c 5.1 93/09/24 */
/*
 * ====================================================
 * Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved.
 *
 * Developed at SunPro, a Sun Microsystems, Inc. business.
 * Permission to use, copy, modify, and distribute this
 * software is freely granted, provided that this notice
 * is preserved.
 * ====================================================
 */

#include "fdlibm.h"
#include <errno.h>

double sqrt(double x)
{
#ifdef _IEEE_LIBM
	return __ieee754_sqrt(x);
#else
	struct exception exc;
	double z;
	z = __ieee754_sqrt(x);
	if (_LIB_VERSION == _IEEE_ || isnan(x)) return z;
	if (x < 0.0) {
	    exc.type = DOMAIN;
	    exc.name = "sqrt";
	    exc.err = 0;
	    exc.arg1 = exc.arg2 = x;
	    if (_LIB_VERSION == _SVID_)
		exc.retval = 0.0;
	    else
		exc.retval = 0.0 / 0.0;
	    if (_LIB_VERSION == _POSIX_)
		errno = EDOM;
	    else if (!matherr(&exc)) {
		errno = EDOM;
	    }
	    if (exc.err != 0)
		errno = exc.err;
	    return exc.retval;
	} else
	    return z;
#endif
}
