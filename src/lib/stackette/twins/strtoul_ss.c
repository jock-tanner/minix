#include <lib.h>
#include <ctype.h>
#include <limits.h>
#include <stdlib.h>
#include <minix/spc.h>

#define between(a, c, z)  ((unsigned) ((c) - (a)) <= (unsigned) ((z) - (a)))

#define F_strtoul
#define QS __stack
#define QE __stack
#define SFX _ss
#include "../spnum2.h"
