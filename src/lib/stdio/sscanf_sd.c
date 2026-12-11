/*
 * sscanf_sd, vsscanf_sd - read formatted input from a string in the stack
 * space. The string is copied to the data space, where the stream reads it;
 * the targets are in the space the S modifier of the conversion says.
 */
#include	<stdio.h>
#include	<stdarg.h>
#include	<stdlib.h>
#include	<string.h>
#include	"loc_incl.h"

int
vsscanf_sd(const __stack char *s, const char *format, va_list ap)
{
	static FILE tmp_stream;
	size_t n = strlen_s(s) + 1;
	char *copy = (char *) malloc(n);
	int retval;

	if (copy == (char *) 0) return EOF;
	strcpy_ds(copy, s);
	tmp_stream._fd     = -1;
	tmp_stream._flags  = _IOREAD + _IONBF + _IOREADING;
	tmp_stream._buf    = (unsigned char *) copy;
	tmp_stream._ptr    = (unsigned char *) copy;
	tmp_stream._count  = n - 1;
	retval = _doscan(&tmp_stream, format, ap);
	free(copy);
	return retval;
}

int
sscanf_sd(const __stack char *s, const char *format, ...)
{
	va_list ap;
	int retval;

	va_start(ap, format);
	retval = vsscanf_sd(s, format, ap);
	va_end(ap);
	return retval;
}
