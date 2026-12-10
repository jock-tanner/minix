#include "loc_incl.h"

/* The same for a buffer in the stack space (_i_compute_s, ADDRSPACE.md). */
__stack char *
_i_compute_s(unsigned long val, int base, __stack char *s, int nrdigits)
{
	int c;

	c= val % base ;
	val /= base ;
	if (val || nrdigits > 1)
		s = _i_compute_s(val, base, s, nrdigits - 1);
	*s++ = (c>9 ? c-10+'a' : c+'0');
	return s;
}
