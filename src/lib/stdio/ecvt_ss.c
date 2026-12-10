#include <stdio.h>
#include "loc_incl.h"

#ifndef NOFLOAT
char *_ecvt(long double value, int ndigit, int *decpt, int *sign);
char *_fcvt(long double value, int ndigit, int *decpt, int *sign);

/* The results in locals (ADDRSPACE.md): decpt and sign are in the stack space. */
char *
_ecvt_ss(long double value, int ndigit, int __stack *decpt, int __stack *sign)
{
	static int dp, sg;
	char *s = _ecvt(value, ndigit, &dp, &sg);

	*decpt = dp;
	*sign = sg;
	return s;
}

char *
_fcvt_ss(long double value, int ndigit, int __stack *decpt, int __stack *sign)
{
	static int dp, sg;
	char *s = _fcvt(value, ndigit, &dp, &sg);

	*decpt = dp;
	*sign = sg;
	return s;
}

#endif
