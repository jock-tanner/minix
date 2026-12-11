#include <lib.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <errno.h>
#include <sys/stat.h>
#include <minix/spc.h>

#define F_execve
#define SFX _dsd
#define PT const char *
#define AT __stack char *const __stack *
#define ET char *const *
#define PATHFLAG 0
#include "../spexec2.h"
