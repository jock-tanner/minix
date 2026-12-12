/* fptest: the floating point (IEEE 754 in software, see mach/stackette/libfp)
 * from a program of the old model (fptest) and from one with a stack space of
 * its own (fptests, compiled with -Vk).
 *
 * Prints a letter for each check, upper case when it is right: A double
 * multiply, B double to int, C divide, D float to double, E negation and
 * compares, F NaN, G infinity, H denormals, I integer conversions, K frexp
 * and modf, L single arithmetic, M strtod; then 3.375 0.1 1.234568e+04 from printf.
 */
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

static void put(int c, int ok)
{
  putchar(ok ? c : c + 'a' - 'A');
}

int main(argc, argv)
int argc;
char **argv;
{
  volatile double x = 1.5, y = 2.25, zero = 0.0, big = 1e300;
  volatile float fa = 1.5f, fb = 2.5f, f01 = 0.1f, fz = 0.0f;
  float fnn;
  double n, z, tiny, ip, fr;
  long l;
  unsigned long ul;
  int i, e;

  put('A', x * y == 3.375);
  put('B', (int) (x + y * 100.0) == 226);
  put('C', 10.0 / (x + x + 1.0) == 2.5);
  put('D', (double) f01 > 0.1 && (double) f01 < 0.1000001);
  put('E', -x < 0 && -zero == 0.0 && x > y - 1.0 && x >= 1.5 && x <= 1.5 && x != y);
  n = zero / zero;
  put('F', n != n && !(n < 1.0) && !(n > 1.0) && !(n == n) && !(n <= 1.0) && !(n >= 1.0));
  fnn = fz / fz;
  put('F', fnn != fnn && !(fnn > 1.0f) && !(fnn < 1.0f) && !(fnn == fnn) && !(fnn >= fa) && !(fnn <= fa));
  z = 1.0 / zero;
  n = z - z;
  put('G', z > big && -z < -big && n != n);
  tiny = 1.0;
  for (i = 0; i < 1074; i++)
	tiny *= 0.5;
  put('H', tiny > 0.0 && tiny * 0.5 == 0.0 && tiny * 2.0 > tiny);
  l = (long) (x * -2.66);
  ul = (unsigned long) (x * 2.0e9);
  put('I', l == -3 && ul == 3000000000UL && (double) (long) -5 == -5.0 &&
	(double) 2147483647L == 2147483647.0 && (long) (double) -2147483647L == -2147483647L);
  fr = frexp(12.0 * x / x, &e);
  put('K', fr == 0.75 && e == 4);
  fr = modf(x * 4.0 + 0.25, &ip);
  put('K', ip == 6.0 && fr == 0.25);
  put('L', fa * fb == 3.75f && fa - fb == -1.0f && fb / fa > 1.6666f && fa + fb == 4.0f);
  put('M', strtod("2.5e3", (char **) 0) == 2500.0);
  putchar('\n');
  printf("%.3f %g %e\n", x * y, 0.1, 12345.678);
  return 0;
}
