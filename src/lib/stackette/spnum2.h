/* strtol() and strtoul() for the combinations of spaces. Included by spnum.c
 * with SFX (_sd, _ds, _ss), QS the space of the string and QE the space the
 * pointer *endptr is in (__stack or __data).
 */
#define PASTE(a, b) a##b
#define CAT(a, b) PASTE(a, b)
#define N(f) CAT(f, SFX)

#if defined(F_strtol) || defined(F_strtoul)
static unsigned long
N(string2long)(nptr, endptr, base, is_signed)
_CONST QS char *nptr;
QS char * QE *endptr;
int base;
int is_signed;
{
  register unsigned int v;
  register unsigned long val = 0;
  register int c;
  int ovfl = 0, sign = 1;
  _CONST QS char *startnptr = nptr, *nrstart;

  if (endptr) *endptr = (QS char *) nptr;
  while (isspace(*nptr)) nptr++;
  c = *nptr;

  if (c == '-' || c == '+') {
	if (c == '-') sign = -1;
	nptr++;
  }
  nrstart = nptr;			/* start of the number */

  /* When base is 0, the syntax determines the actual base */
  if (base == 0) {
	if (*nptr == '0') {
		if (*++nptr == 'x' || *nptr == 'X') {
			base = 16;
			nptr++;
		} else base = 8;
	} else base = 10;
  } else if (base == 16 && *nptr == '0' && (*++nptr == 'x' || *nptr == 'X'))
	nptr++;

  for (;;) {
	c = *nptr;
	if (between('0', c, '9')) {
		v = c - '0';
	} else if (between('a', c, 'z')) {
		v = c - 'a' + 0xa;
	} else if (between('A', c, 'Z')) {
		v = c - 'A' + 0xA;
	} else {
		break;
	}
	if (v >= base) break;
	if (val > (ULONG_MAX - v) / base) ovfl++;
	val = (val * base) + v;
	nptr++;
  }
  if (endptr) {
	if (nrstart == nptr) *endptr = (QS char *) startnptr;
	else *endptr = (QS char *) nptr;
  }

  if (!ovfl) {
	/* Overflow is only possible when converting a signed long. */
	if (is_signed
	    && ((sign < 0 && val > -(unsigned long) LONG_MIN)
		|| (sign > 0 && val > LONG_MAX)))
		ovfl++;
  }

  if (ovfl) {
	errno = ERANGE;
	if (is_signed) {
		if (sign < 0) return LONG_MIN;
		else return LONG_MAX;
	} else return ULONG_MAX;
  }
  return (long) sign * val;
}

#endif

#ifdef F_strtol
PUBLIC long N(strtol)(nptr, endptr, base)
_CONST QS char *nptr;
QS char * QE *endptr;
int base;
{
  return (signed long) N(string2long)(nptr, endptr, base, 1);
}

#endif

#ifdef F_strtoul
PUBLIC unsigned long N(strtoul)(nptr, endptr, base)
_CONST QS char *nptr;
QS char * QE *endptr;
int base;
{
  return (unsigned long) N(string2long)(nptr, endptr, base, 0);
}

#endif

#undef PASTE
#undef CAT
#undef N
