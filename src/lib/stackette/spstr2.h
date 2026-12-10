/* The string functions with two pointers, once for each combination of spaces.
 * Included by spstr.c with SFX (_sd, _ds, _ss), Q1 and Q2 (__stack or __data)
 * the spaces of the first and the second pointer.
 */
#define PASTE(a, b) a##b
#define CAT(a, b) PASTE(a, b)
#define N(f) CAT(f, SFX)

#ifdef F_strcpy
PUBLIC Q1 char *N(strcpy)(s1, s2)
Q1 char *s1;
_CONST Q2 char *s2;
{
  Q1 char *p = s1;

  while ((*p++ = *s2++) != 0)
	;
  return(s1);
}
#endif

#ifdef F_strncpy
PUBLIC Q1 char *N(strncpy)(s1, s2, n)
Q1 char *s1;
_CONST Q2 char *s2;
size_t n;
{
  Q1 char *p = s1;

  while (n > 0) {
	n--;
	if ((*p++ = *s2++) == 0) break;
  }
  while (n-- > 0) *p++ = 0;
  return(s1);
}
#endif

#ifdef F_strcat
PUBLIC Q1 char *N(strcat)(s1, s2)
Q1 char *s1;
_CONST Q2 char *s2;
{
  Q1 char *p = s1;

  while (*p != 0) p++;
  while ((*p++ = *s2++) != 0)
	;
  return(s1);
}
#endif

#ifdef F_strncat
PUBLIC Q1 char *N(strncat)(s1, s2, n)
Q1 char *s1;
_CONST Q2 char *s2;
size_t n;
{
  Q1 char *p = s1;

  while (*p != 0) p++;
  while (n > 0 && (*p = *s2++) != 0) {
	p++;
	n--;
  }
  *p = 0;
  return(s1);
}
#endif

#ifdef F_strcmp
PUBLIC int N(strcmp)(s1, s2)
_CONST Q1 char *s1;
_CONST Q2 char *s2;
{
  while (*s1 == *s2) {
	if (*s1 == 0) return(0);
	s1++;
	s2++;
  }
  return((unsigned char) *s1 - (unsigned char) *s2);
}
#endif

#ifdef F_strncmp
PUBLIC int N(strncmp)(s1, s2, n)
_CONST Q1 char *s1;
_CONST Q2 char *s2;
size_t n;
{
  while (n > 0) {
	if (*s1 != *s2) return((unsigned char) *s1 - (unsigned char) *s2);
	if (*s1 == 0) return(0);
	s1++;
	s2++;
	n--;
  }
  return(0);
}
#endif

#ifdef F_memcpy
PUBLIC Q1 void *N(memcpy)(s1, s2, n)
Q1 void *s1;
_CONST Q2 void *s2;
size_t n;
{
  Q1 char *p1 = s1;
  _CONST Q2 char *p2 = s2;

  while (n-- > 0) *p1++ = *p2++;
  return(s1);
}
#endif

#ifdef F_memmove
PUBLIC Q1 void *N(memmove)(s1, s2, n)
Q1 void *s1;
_CONST Q2 void *s2;
size_t n;
{
  Q1 char *p1 = s1;
  _CONST Q2 char *p2 = s2;

  /* Addresses of different spaces are not comparable, nor do they overlap. */
  if (BACKWARD(p1, p2)) {
	p1 += n;
	p2 += n;
	while (n-- > 0) *--p1 = *--p2;
  } else {
	while (n-- > 0) *p1++ = *p2++;
  }
  return(s1);
}
#endif

#ifdef F_memcmp
PUBLIC int N(memcmp)(s1, s2, n)
_CONST Q1 void *s1;
_CONST Q2 void *s2;
size_t n;
{
  _CONST Q1 unsigned char *p1 = s1;
  _CONST Q2 unsigned char *p2 = s2;

  while (n-- > 0) {
	if (*p1 != *p2) return(*p1 - *p2);
	p1++;
	p2++;
  }
  return(0);
}
#endif

#ifdef F_strstr
PUBLIC Q1 char *N(strstr)(s1, s2)
_CONST Q1 char *s1;
_CONST Q2 char *s2;
{
  _CONST Q1 char *p;
  _CONST Q2 char *q;

  if (*s2 == 0) return((Q1 char *) s1);
  for (; *s1 != 0; s1++) {
	p = s1;
	q = s2;
	while (*q != 0 && *p == *q) {
		p++;
		q++;
	}
	if (*q == 0) return((Q1 char *) s1);
  }
  return(0);
}
#endif

#ifdef F_strpbrk
PUBLIC Q1 char *N(strpbrk)(s1, s2)
_CONST Q1 char *s1;
_CONST Q2 char *s2;
{
  _CONST Q2 char *q;

  for (; *s1 != 0; s1++) {
	for (q = s2; *q != 0; q++)
		if (*q == *s1) return((Q1 char *) s1);
  }
  return(0);
}
#endif

#ifdef F_strspn
PUBLIC size_t N(strspn)(s1, s2)
_CONST Q1 char *s1;
_CONST Q2 char *s2;
{
  _CONST Q1 char *p = s1;
  _CONST Q2 char *q;

  for (; *p != 0; p++) {
	for (q = s2; *q != *p; q++)
		if (*q == 0) return(p - s1);
  }
  return(p - s1);
}
#endif

#ifdef F_strcspn
PUBLIC size_t N(strcspn)(s1, s2)
_CONST Q1 char *s1;
_CONST Q2 char *s2;
{
  _CONST Q1 char *p = s1;
  _CONST Q2 char *q;

  for (; *p != 0; p++) {
	for (q = s2; *q != 0; q++)
		if (*q == *p) return(p - s1);
  }
  return(p - s1);
}
#endif

#undef PASTE
#undef CAT
#undef N
