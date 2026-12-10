/*
 * vsprintf_sd - print formatted output on an array in the stack space
 */

#include	<stdio.h>
#include	<stdarg.h>
#include	<limits.h>
#include	<string.h>
#include	"loc_incl.h"

/* The destination in the stack space (vsnprintf_sd, ADDRSPACE.md): the output
 * goes to a chunk in the data space and from there to the destination.
 */
static unsigned char schunk[128];
static __stack char *sdst;
static size_t sroom;

static void
sdrain(FILE *stream)
{
	size_t n = stream->_ptr - stream->_buf;

	if (n > sroom) n = sroom;
	memcpy_sd(sdst, stream->_buf, n);
	sdst += n;
	sroom -= n;
}

int
_sflush(int c, FILE *stream)
{
	sdrain(stream);
	stream->_ptr = stream->_buf;
	*stream->_ptr++ = c;
	stream->_count = sizeof(schunk) - 1;
	return (unsigned char) c;
}

int
vsnprintf_sd(__stack char *s, size_t n, const char *format, va_list arg)
{
	int retval;
	static FILE tmp_stream;

	if (n == 0) {
		sroom = 0;
	} else {
		sroom = n - 1;
	}
	sdst = s;
	_sflushp = _sflush;
	tmp_stream._fd     = -2;
	tmp_stream._flags  = _IOWRITE + _IONBF + _IOWRITING;
	tmp_stream._buf    = schunk;
	tmp_stream._ptr    = schunk;
	tmp_stream._count  = sizeof(schunk);

	retval = _doprnt(format, arg, &tmp_stream);
	sdrain(&tmp_stream);
	if (n != 0) *sdst = '\0';

	return retval;
}

int
vsprintf_sd(__stack char *s, const char *format, va_list arg)
{
	return vsnprintf_sd(s, INT_MAX, format, arg);
}
