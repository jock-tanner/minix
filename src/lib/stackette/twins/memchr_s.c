#include <lib.h>
#include <string.h>
#include <minix/spc.h>

PUBLIC __stack void *memchr_s(s, c, n)
_CONST __stack void *s;
int c;
size_t n;
{
  _CONST __stack unsigned char *p = s;

  while (n-- > 0) {
	if (*p == (unsigned char) c) return((__stack void *) p);
	p++;
  }
  return(0);
}
