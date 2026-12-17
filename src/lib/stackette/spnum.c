/* Number conversions for strings in the stack space: atoi_s(), atol_s(),
 * atof_s() and strtod. strtol() and strtoul() are in twins/ (the first letter
 * of the suffix is the space of the string, the second the space of the variable
 * *endptr is). Compiled with -Vk.
 */
#include <lib.h>
#include <stdlib.h>
#include <string.h>
#include <minix/spc.h>

PUBLIC int atoi_s(nptr)
_CONST __stack char *nptr;
{
  return strtol_sd(nptr, (__stack char **) NULL, 10);
}

PUBLIC long atol_s(nptr)
_CONST __stack char *nptr;
{
  return strtol_sd(nptr, (__stack char **) NULL, 10);
}

/* strtod() for the stack space: strtod_sd, strtod_ds and strtod_ss are like
 * strtol_sd and so on. The string is copied, so it is not longer than 63
 * characters.
 */
#define NUMSIZE 64

PUBLIC double strtod_ds(nptr, endptr)
_CONST char *nptr;
char * __stack *endptr;
{
  static char *e;
  double r = strtod(nptr, &e);

  if (endptr) *endptr = e;
  return(r);
}

PUBLIC double strtod_sd(nptr, endptr)
_CONST __stack char *nptr;
__stack char **endptr;
{
  static char buf[NUMSIZE];
  static char *e;
  double r;

  strncpy_ds(buf, nptr, NUMSIZE - 1);
  buf[NUMSIZE - 1] = 0;
  r = strtod(buf, &e);
  if (endptr) *endptr = (__stack char *) nptr + (e - buf);
  return(r);
}

PUBLIC double strtod_ss(nptr, endptr)
_CONST __stack char *nptr;
__stack char * __stack *endptr;
{
  static char buf[NUMSIZE];
  static char *e;
  double r;

  strncpy_ds(buf, nptr, NUMSIZE - 1);
  buf[NUMSIZE - 1] = 0;
  r = strtod(buf, &e);
  if (endptr) *endptr = (__stack char *) nptr + (e - buf);
  return(r);
}

PUBLIC double atof_s(nptr)
_CONST __stack char *nptr;
{
  return(strtod_sd(nptr, (__stack char **) NULL));
}
