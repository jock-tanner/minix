/* frexp() and modf() with the result pointer in the stack space (frexp_s,
 * modf_s, see ADDRSPACE.md). Compiled with -Vk.
 */
#include <lib.h>
#include <math.h>
#include <minix/spc.h>

PUBLIC double frexp_s(x, exp)
double x;
int __stack *exp;
{
  static int e;			/* in the data space */
  double r = frexp(x, &e);

  *exp = e;
  return(r);
}

PUBLIC double modf_s(x, iptr)
double x;
double __stack *iptr;
{
  static double ip;		/* in the data space */
  double r = modf(x, &ip);

  *iptr = ip;
  return(r);
}
