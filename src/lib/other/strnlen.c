/* strnlen() - the length of a string, looking at no more than n bytes. */

#include <string.h>

size_t strnlen(s, n)
const char *s;
size_t n;
{
  register const char *p = s;

  while (n > 0 && *p != 0) {
	p++;
	n--;
  }
  return p - s;
}
