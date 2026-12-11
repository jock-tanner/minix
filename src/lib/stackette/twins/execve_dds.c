#include <lib.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <errno.h>
#include <sys/stat.h>
#include <minix/spc.h>

#define F_execve
#define SFX _dds
#define PT const char *
#define AT char *const *
#define ET __stack char *const __stack *
#define PATHFLAG 0
#include "../spexec2.h"
