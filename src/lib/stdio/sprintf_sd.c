#include <stdio.h>
#include <stdarg.h>
#include <limits.h>
#include "loc_incl.h"

int
sprintf_sd(__stack char *s, const char *format, ...)
{
	va_list ap;
	int retval;

	va_start(ap, format);
	retval = vsnprintf_sd(s, INT_MAX, format, ap);
	va_end(ap);
	return retval;
}

int
snprintf_sd(__stack char *s, size_t n, const char *format, ...)
{
	va_list ap;
	int retval;

	va_start(ap, format);
	retval = vsnprintf_sd(s, n, format, ap);
	va_end(ap);
	return retval;
}
