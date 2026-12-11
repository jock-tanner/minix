#include <lib.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <errno.h>
#include <sys/stat.h>
#include <minix/spc.h>

#define F_execve
#define SFX _ssd
#define PT const __stack char *
#define AT __stack char *const __stack *
#define ET char *const *
#define PATHFLAG SPC_P1
#include "../spexec2.h"
