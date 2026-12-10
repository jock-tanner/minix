#include <lib.h>
#include <string.h>
#include <minix/spc.h>

PUBLIC __stack char *strrchr_s(s, c)
_CONST __stack char *s;
int c;
{
  _CONST __stack char *r = 0;

  do {
	if (*s == (char) c) r = s;
  } while (*s++ != 0);
  return((__stack char *) r);
}
