#include <lib.h>
#include <string.h>
#include <minix/spc.h>

#define F_strpbrk
#define Q1 __data
#define Q2 __stack
#define SFX _ds
#define BACKWARD(p1, p2) 0
#include "../spstr2.h"
