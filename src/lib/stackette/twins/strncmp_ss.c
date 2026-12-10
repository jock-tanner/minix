#include <lib.h>
#include <string.h>
#include <minix/spc.h>

#define F_strncmp
#define Q1 __stack
#define Q2 __stack
#define SFX _ss
#define BACKWARD(p1, p2) ((p2) < (p1))
#include "../spstr2.h"
