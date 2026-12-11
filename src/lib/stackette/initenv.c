/* The environment of a process is built by exec at the top of its stack space
 * (ADDRSPACE.md). crtso calls _initenv() before main() to copy it to the data
 * space, where environ, getenv(), putenv() and execve() keep it, so that
 * environ is an ordinary char **. Compiled with -Vk.
 */
#include <lib.h>
#include <unistd.h>

extern char ***_penviron;

static char *noenv[1];		/* in the data space */

PUBLIC void _initenv()
{
  __stack char *__stack *src;
  char **v;
  char *s, *base;
  __stack char *p;
  size_t n, len, i;

  src = (__stack char *__stack *) *_penviron;
  if (src == 0) return;

  if (src[0] == 0) {
	*_penviron = noenv;
	return;
  }
  n = len = 0;
  for (; src[n] != 0; n++) {
	for (p = src[n]; *p != 0; p++) len++;
	len++;
  }
  len = (len + 1) & ~1;
  base = sbrk((n + 1) * sizeof(char *) + len);
  if (base == (char *) -1) {
	*_penviron = noenv;		/* no room: no environment */
	return;
  }
  v = (char **) base;
  s = base + (n + 1) * sizeof(char *);
  for (i = 0; i < n; i++) {
	v[i] = s;
	for (p = src[i]; (*s = *p) != 0; p++) s++;
	s++;
  }
  v[n] = 0;
  *_penviron = v;
}
