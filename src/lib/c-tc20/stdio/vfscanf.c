/*-
 * Copyright (c) 1990 The Regents of the University of California.
 * All rights reserved.
 *
 * This code is derived from software contributed to Berkeley by
 * Chris Torek.
 */

#include <_ansi.h>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include "local.h"

#ifndef NO_FLOATING_POINT
#define FLOATING_POINT
#endif

#ifdef FLOATING_POINT
#include "../../libc/stdio/floatio.h"
#define	BUF	(MAXEXP+MAXFRACT+3)	/* 3 = sign + decimal point + NUL */
#else
#define	BUF	40
#endif

/*
 * Flags used during conversion.
 */

#define	LONG		0x01	/* l: long or double */
#define	LONGDBL		0x02	/* L: long double; unimplemented */
#define	SHORT		0x04	/* h: short */
#define	SUPPRESS	0x08	/* suppress assignment */
#define	POINTER		0x10	/* weird %p pointer (`fake hex') */
#define	NOSKIP		0x20	/* do not skip blanks */

/*
 * The following are used in numeric conversions only:
 * SIGNOK, NDIGITS, DPTOK, and EXPOK are for floating point;
 * SIGNOK, NDIGITS, PFXOK, and NZDIGITS are for integral.
 */

#define	SIGNOK		0x40	/* +/- is (still) legal */
#define	NDIGITS		0x80	/* no digits detected */

#define	DPTOK		0x100	/* (float) decimal point is still legal */
#define	EXPOK		0x200	/* (float) exponent (e+3, etc) still legal */

#define	PFXOK		0x100	/* 0x prefix is (still) legal */
#define	NZDIGITS	0x200	/* no zero digits detected */

/*
 * Conversion types.
 */

#define	CT_CHAR		0	/* %c conversion */
#define	CT_CCL		1	/* %[...] conversion */
#define	CT_STRING	2	/* %s conversion */
#define	CT_INT		3	/* integer, i.e., strtol or strtoul */
#define	CT_FLOAT	4	/* floating, i.e., strtod */

#define u_char unsigned char
#define u_long unsigned long

#define BufferEmpty (fp->_r <= 0 && __srefill(fp))

static char *__sccl(char *tab, char *fmt);

int __svfscanf(register FILE *fp, char const *fmt0, va_list ap)
{
	register char *fmt = (char *)fmt0;
	register int c;		/* character from format, or conversion */
	register size_t width;	/* field width, or 0 */
	register char *p;	/* points into all kinds of strings */
	register int n;		/* handy integer */
	register int flags;	/* flags as defined above */
	register char *p0;	/* saves original value of p when necessary */
	int nassigned;		/* number of fields assigned */
	int nread;		/* number of characters consumed from fp */
	int base = 0;		/* base argument to strtol/strtoul */
	wchar_t wc;

	u_long (*ccfn)(const char *, char **, int) = 0;
	char ccltab[256];	/* character class table for %[...] */
	char buf[BUF];		/* buffer for numeric conversions */
	char *lptr;
	int nbytes = 1;

	short *sp;
	int *ip;
	float *flp;
	_LONG_DOUBLE *ldp;
	double *dp;
	long *lp;

	static const short basefix[17] =
		{ 10, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16 };

	nassigned = 0;
	nread = 0;
	for (;;) {
		wc = *fmt;
		fmt += nbytes;
		if (wc == 0)
			return nassigned;
		if (nbytes == 1 && isspace(wc)) {
			for (;;) {
				if (BufferEmpty)
					return nassigned;
				if (!isspace(*fp->_p))
					break;
				nread++, fp->_r--, fp->_p++;
			}
			continue;
		}
		if (wc != '%')
			goto literal;
		width = 0;
		flags = 0;

		/*
		 * switch on the format.  continue if done; break once format
		 * type is derived.
		 */

	again:
		c = *fmt++;

		switch (c) {
		case '%':
		literal:
			lptr = fmt - nbytes;
			for (c = 0; c < nbytes; c++) {
				if (BufferEmpty)
					goto input_failure;
				if (*fp->_p != *lptr)
					goto match_failure;
				fp->_r--, fp->_p++;
				nread++;
				lptr++;
			}
			continue;

		case '*':
			flags |= SUPPRESS;
			goto again;
		case 'l':
			flags |= LONG;
			goto again;
		case 'L':
			flags |= LONGDBL;
			goto again;
		case 'h':
			flags |= SHORT;
			goto again;

		case '0':
		case '1':
		case '2':
		case '3':
		case '4':
		case '5':
		case '6':
		case '7':
		case '8':
		case '9':
			width = width * 10 + c - '0';
			goto again;

		case 'D':
			flags |= LONG;
			/* FALLTHROUGH */
		case 'd':
			c = CT_INT;
			ccfn = (u_long (*)(const char *, char **, int))strtol;
			base = 10;
			break;

		case 'i':
			c = CT_INT;
			ccfn = (u_long (*)(const char *, char **, int))strtol;
			base = 0;
			break;

		case 'O':
			flags |= LONG;
			/* FALLTHROUGH */
		case 'o':
			c = CT_INT;
			ccfn = strtoul;
			base = 8;
			break;

		case 'u':
			c = CT_INT;
			ccfn = strtoul;
			base = 10;
			break;

		case 'X':
		case 'x':
			flags |= PFXOK;	/* enable 0x prefixing */
			c = CT_INT;
			ccfn = strtoul;
			base = 16;
			break;

#ifdef FLOATING_POINT
		case 'E':
		case 'G':
		case 'e':
		case 'f':
		case 'g':
			c = CT_FLOAT;
			break;
#endif

		case 's':
			c = CT_STRING;
			break;

		case '[':
			fmt = __sccl(ccltab, fmt);
			flags |= NOSKIP;
			c = CT_CCL;
			break;

		case 'c':
			flags |= NOSKIP;
			c = CT_CHAR;
			break;

		case 'p':	/* pointer format is like hex */
			flags |= POINTER | PFXOK;
			c = CT_INT;
			ccfn = strtoul;
			base = 16;
			break;

		case 'n':
			if (flags & SUPPRESS)	/* ??? */
				continue;
			if (flags & SHORT) {
				sp = va_arg(ap, short *);
				*sp = nread;
			} else if (flags & LONG) {
				lp = va_arg(ap, long *);
				*lp = nread;
			} else {
				ip = va_arg(ap, int *);
				*ip = nread;
			}
			continue;

		/*
		 * Disgusting backwards compatibility hacks.	XXX
		 */
		case '\0':	/* compat */
			return EOF;

		default:	/* compat */
			if (isupper(c))
				flags |= LONG;
			c = CT_INT;
			ccfn = (u_long (*)(const char *, char **, int))strtol;
			base = 10;
			break;
		}

		/*
		 * We have a conversion that requires input.
		 */
		if (BufferEmpty)
			goto input_failure;

		/*
		 * Consume leading white space, except for formats that
		 * suppress this.
		 */
		if ((flags & NOSKIP) == 0) {
			while (isspace(*fp->_p)) {
				nread++;
				if (--fp->_r > 0)
					fp->_p++;
				else
#ifndef CYGNUS_NEC
				if (__srefill(fp))
#endif
					goto input_failure;
			}
		}

		/*
		 * Do the conversion.
		 */
		switch (c) {

		case CT_CHAR:
			if (width == 0)
				width = 1;
			if (flags & SUPPRESS) {
				size_t sum = 0;

				for (;;) {
					if ((n = fp->_r) < width) {
						sum += n;
						width -= n;
						fp->_p += n;
#ifndef CYGNUS_NEC
						if (__srefill(fp)) {
#endif
							if (sum == 0)
								goto input_failure;
							break;
#ifndef CYGNUS_NEC
						}
#endif
					} else {
						sum += width;
						fp->_r -= width;
						fp->_p += width;
						break;
					}
				}
				nread += sum;
			} else {
#ifdef CYGNUS_NEC
				int r = fread((_PTR)va_arg(ap, char *), 1, width, fp);
#else
				size_t r = fread((_PTR)va_arg(ap, char *), 1, width, fp);
#endif

				if (r == 0)
					goto input_failure;
				nread += r;
				nassigned++;
			}
			break;

		case CT_CCL:
			if (width == 0)
				width = ~0;	/* `infinity' */
			if (flags & SUPPRESS) {
				n = 0;
				while (ccltab[*fp->_p]) {
					n++, fp->_r--, fp->_p++;
					if (--width == 0)
						break;
					if (BufferEmpty) {
						if (n == 0)
							goto input_failure;
						break;
					}
				}
				if (n == 0)
					goto match_failure;
			} else {
				p0 = p = va_arg(ap, char *);
				while (ccltab[*fp->_p]) {
					fp->_r--;
					*p++ = *fp->_p++;
					if (--width == 0)
						break;
					if (BufferEmpty) {
						if (p == p0)
							goto input_failure;
						break;
					}
				}
				n = p - p0;
				if (n == 0)
					goto match_failure;
				*p = 0;
				nassigned++;
			}
			nread += n;
			break;

		case CT_STRING:
			if (width == 0)
				width = ~0;
			if (flags & SUPPRESS) {
				n = 0;
				while (!isspace(*fp->_p)) {
					n++, fp->_r--, fp->_p++;
					if (--width == 0)
						break;
					if (BufferEmpty)
						break;
				}
				nread += n;
			} else {
				p0 = p = va_arg(ap, char *);
				while (!isspace(*fp->_p)) {
					fp->_r--;
					*p++ = *fp->_p++;
					if (--width == 0)
						break;
					if (BufferEmpty)
						break;
				}
				*p = 0;
				nread += p - p0;
				nassigned++;
			}
			break;

		case CT_INT:
			if (--width > sizeof(buf) - 2)
				width = sizeof(buf) - 2;
			width++;
			flags |= SIGNOK | NDIGITS | NZDIGITS;
			for (p = buf; width; width--) {
				c = *fp->_p;
				switch (c) {

				case '0':
					if (base == 0) {
						base = 8;
						flags |= PFXOK;
					}
					if (flags & NZDIGITS)
						flags &= ~(SIGNOK | NZDIGITS | NDIGITS);
					else
						flags &= ~(SIGNOK | PFXOK | NDIGITS);
					goto ok;

				case '1':
				case '2':
				case '3':
				case '4':
				case '5':
				case '6':
				case '7':
					base = basefix[base];
					flags &= ~(SIGNOK | PFXOK | NDIGITS);
					goto ok;

				case '8':
				case '9':
					base = basefix[base];
					if (base <= 8)
						break;	/* not legal here */
					flags &= ~(SIGNOK | PFXOK | NDIGITS);
					goto ok;

				case 'A':
				case 'B':
				case 'C':
				case 'D':
				case 'E':
				case 'F':
				case 'a':
				case 'b':
				case 'c':
				case 'd':
				case 'e':
				case 'f':
					if (base <= 10)
						break;
					flags &= ~(SIGNOK | PFXOK | NDIGITS);
					goto ok;

				case '+':
				case '-':
					if (flags & SIGNOK) {
						flags &= ~SIGNOK;
						goto ok;
					}
					break;

				case 'x':
				case 'X':
					if (flags & PFXOK && p == buf + 1) {
						base = 16;	/* if %i */
						flags &= ~PFXOK;
						goto ok;
					}
					break;
				}

				break;
			ok:
				*p++ = c;
				if (--fp->_r > 0)
					fp->_p++;
				else
#ifndef CYGNUS_NEC
				if (__srefill(fp))
#endif
					break;
			}

			if (flags & NDIGITS) {
				if (p > buf)
					(void)ungetc(*--p, fp);
				goto match_failure;
			}
			c = p[-1];
			if (c == 'x' || c == 'X') {
				--p;
				(void)ungetc(c, fp);
			}
			if ((flags & SUPPRESS) == 0) {
				u_long res;

				*p = 0;
				res = (*ccfn)(buf, (char **)NULL, base);
				if (flags & POINTER)
					*(va_arg(ap, _PTR *)) = (_PTR)res;
				else if (flags & SHORT) {
					sp = va_arg(ap, short *);
					*sp = res;
				} else if (flags & LONG) {
					lp = va_arg(ap, long *);
					*lp = res;
				} else {
					ip = va_arg(ap, int *);
					*ip = res;
				}
				nassigned++;
			}
			nread += p - buf;
			break;

#ifdef FLOATING_POINT
		case CT_FLOAT:
			if (--width > sizeof(buf) - 2)
				width = sizeof(buf) - 2;
			width++;
			flags |= SIGNOK | NDIGITS | DPTOK | EXPOK;
			for (p = buf; width; width--) {
				c = *fp->_p;
				switch (c) {

				case '0':
				case '1':
				case '2':
				case '3':
				case '4':
				case '5':
				case '6':
				case '7':
				case '8':
				case '9':
					flags &= ~(SIGNOK | NDIGITS);
					goto fok;

				case '+':
				case '-':
					if (flags & SIGNOK) {
						flags &= ~SIGNOK;
						goto fok;
					}
					break;
				case '.':
					if (flags & DPTOK) {
						flags &= ~(SIGNOK | DPTOK);
						goto fok;
					}
					break;
				case 'e':
				case 'E':
					if ((flags & (EXPOK | NDIGITS)) == EXPOK) {
						flags = (flags & ~(EXPOK | DPTOK)) | SIGNOK | NDIGITS;
						goto fok;
					}
					break;
				}
				break;
			fok:
				*p++ = c;
				if (--fp->_r > 0)
					fp->_p++;
				else
#ifndef CYGNUS_NEC
				if (__srefill(fp))
#endif
					break;
			}
			if (flags & NDIGITS) {
				if (flags & EXPOK) {
					while (p > buf)
						ungetc(*--p, fp);
					goto match_failure;
				}
				c = *--p;
				if (c != 'e' && c != 'E') {
					(void)ungetc(c, fp);
					c = *--p;
				}
				(void)ungetc(c, fp);
			}
			if ((flags & SUPPRESS) == 0) {
				double res;

				*p = 0;
				res = atof(buf);
				if (flags & LONG) {
					dp = va_arg(ap, double *);
					*dp = res;
				} else if (flags & LONGDBL) {
					ldp = va_arg(ap, _LONG_DOUBLE *);
					*ldp = res;
				} else {
					flp = va_arg(ap, float *);
					*flp = res;
				}
				nassigned++;
			}
			nread += p - buf;
			break;
#endif /* FLOATING_POINT */
		}
	}
input_failure:
	return nassigned ? nassigned : -1;
match_failure:
	return nassigned;
}

static char *__sccl(register char *tab, register char *fmt)
{
	register int c, n, v;

	c = *fmt++;
	if (c == '^') {
		v = 1;
		c = *fmt++;
	} else
		v = 0;
	for (n = 0; n < 256; n++)
		tab[n] = v;
	if (c == 0)
		return fmt - 1;

	v = 1 - v;
	for (;;) {
		tab[c] = v;
	doswitch:
		n = *fmt++;
		switch (n) {

		case 0:
			return fmt - 1;

		case '-':
			n = *fmt;
			if (n == ']' || n < c) {
				c = '-';
				break;
			}
			fmt++;
			do {
				tab[++c] = v;
			} while (c < n);
			goto doswitch;

		case ']':
			return fmt;

		default:
			c = n;
			break;
		}
	}
}
