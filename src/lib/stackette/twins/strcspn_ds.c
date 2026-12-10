#include <lib.h>
#include <string.h>
#include <minix/spc.h>

#define F_strcspn
#define Q1 __data
#define Q2 __stack
#define SFX _ds
#define BACKWARD(p1, p2) 0
#include "../spstr2.h"
