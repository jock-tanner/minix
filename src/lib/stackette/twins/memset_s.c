#include <lib.h>
#include <string.h>
#include <minix/spc.h>

PUBLIC __stack void *memset_s(s, c, n)
__stack void *s;
int c;
size_t n;
{
  __stack char *p = s;

  while (n-- > 0) *p++ = c;
  return(s);
}
