#include <lib.h>
#include <string.h>
#include <minix/spc.h>

PUBLIC __stack char *strchr_s(s, c)
_CONST __stack char *s;
int c;
{
  do {
	if (*s == (char) c) return((__stack char *) s);
  } while (*s++ != 0);
  return(0);
}
