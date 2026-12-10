#include	<stdio.h>
#include	<stdlib.h>
#include	"../stdio/loc_incl.h"

int _fp_hook = 1;

__stack char *
_f_print(va_list __stack *ap, int flags, __stack char *s, char c, int precision)
{
	fprintf(stderr,"cannot print floating point\n");
	exit(EXIT_FAILURE);
}
