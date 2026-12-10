#include <lib.h>
#include <string.h>
#include <minix/spc.h>

#define F_memmove
#define Q1 __stack
#define Q2 __data
#define SFX _sd
#define BACKWARD(p1, p2) 0
#include "../spstr2.h"
