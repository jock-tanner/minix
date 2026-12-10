/* The stdio functions for a buffer in the stack space (ADDRSPACE.md): fgets_sd,
 * fputs_sd, fread_sd, fwrite_sd, gets_s and puts_s. The letters are for the
 * pointer parameters, the stream is always in the data space. Compiled with
 * -Vk.
 */
#include <lib.h>
#include <stdio.h>

PUBLIC __stack char *fgets_sd(buf, n, stream)
__stack char *buf;
int n;
FILE *stream;
{
  register int c;
  register __stack char *p = buf;

  if (n <= 0) return(0);
  while (--n > 0 && (c = getc(stream)) != EOF) {
	*p++ = c;
	if (c == '\n') break;
  }
  if (c == EOF && p == buf) return(0);
  *p = 0;
  return(buf);
}

PUBLIC int fputs_sd(s, stream)
_CONST __stack char *s;
FILE *stream;
{
  while (*s != 0) {
	if (putc(*s++, stream) == EOF) return(EOF);
  }
  return(0);
}

PUBLIC size_t fread_sd(ptr, size, nmemb, stream)
__stack void *ptr;
size_t size;
size_t nmemb;
FILE *stream;
{
  register __stack char *p = ptr;
  register size_t n, count = 0;
  register int c;

  while (count < nmemb) {
	for (n = size; n > 0; n--) {
		if ((c = getc(stream)) == EOF) return(count);
		*p++ = c;
	}
	count++;
  }
  return(count);
}

PUBLIC size_t fwrite_sd(ptr, size, nmemb, stream)
_CONST __stack void *ptr;
size_t size;
size_t nmemb;
FILE *stream;
{
  register _CONST __stack char *p = ptr;
  register size_t n, count = 0;

  while (count < nmemb) {
	for (n = size; n > 0; n--) {
		if (putc(*p++, stream) == EOF) return(count);
	}
	count++;
  }
  return(count);
}

PUBLIC __stack char *gets_s(buf)
__stack char *buf;
{
  register int c;
  register __stack char *p = buf;

  while ((c = getc(stdin)) != EOF && c != '\n') *p++ = c;
  if (c == EOF && p == buf) return(0);
  *p = 0;
  return(buf);
}

PUBLIC int puts_s(s)
_CONST __stack char *s;
{
  if (fputs_sd(s, stdout) == EOF) return(EOF);
  return(putc('\n', stdout) == EOF ? EOF : 0);
}
