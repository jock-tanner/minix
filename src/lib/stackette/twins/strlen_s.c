#include <lib.h>
#include <string.h>
#include <minix/spc.h>

PUBLIC size_t strlen_s(s)
_CONST __stack char *s;
{
  _CONST __stack char *p = s;

  while (*p != 0) p++;
  return(p - s);
}
