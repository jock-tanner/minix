/* ps - print the status of the processes
 *
 *	ps [-][aelxc]
 *
 * Option a gives the processes of all users, l the long format, x those
 * without a terminal, e is a + x, c shows the command lines and not the names. The memory driver puts each process
 * together from the tables of the kernel, MM and FS (MIOCGPSENT); only the
 * command line of a user process is looked up here with option c, in the
 * stack of the process through /dev/mem, and the name the kernel knows is
 * shown if that does not work.
 */

#include <minix/config.h>
#include <sys/types.h>
#include <minix/const.h>
#include <minix/type.h>
#include <minix/com.h>
#include <sys/stat.h>
#include <sys/ioctl.h>
#include <sys/ioc_memory.h>
#include <dirent.h>
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define TTY_MAJ		4
#define ARGLEN		256	/* how much of the command line is shown */
#define RECEIVING_F	0x04	/* p_flags: blocked trying to receive */

#define majdev(dev)	(((dev) >> 8) & 0377)

static int memfd;
static struct psent pe;

/* The name of a tty: the last characters of its name in /dev, or ? */
static char *tname(dev)
unsigned dev;
{
  DIR *dp;
  struct dirent *de;
  struct stat st;
  static char name[NAME_MAX + 5];
  static char path[NAME_MAX + 6];

  if (dev == 0) return "?";
  dp = opendir("/dev");
  if (dp == NULL) return "?";
  while ((de = readdir(dp)) != NULL) {
	if (strncmp(de->d_name, "tty", 3) != 0 && strcmp(de->d_name, "console") != 0)
		continue;
	strcpy(path, "/dev/");
	strncat(path, de->d_name, NAME_MAX);
	if (stat(path, &st) < 0) continue;
	if (!S_ISCHR(st.st_mode) || (unsigned) st.st_rdev != dev) continue;
	strcpy(name, de->d_name[0] == 't' ? de->d_name + 3 : "co");
	closedir(dp);
	return name;
  }
  closedir(dp);
  return "?";
}

/* The command line of a user process from the initial frame of its stack:
 * argc, the argv pointers, then the strings. NULL if it cannot be read.
 */
static char *get_args()
{
  static union {
	unsigned u[ARGLEN / sizeof(unsigned)];
	char c[ARGLEN];
  } stk;
  long off, frame;
  int cnt, nargv, neos;
  unsigned argv0;
  char *cp, *args;

  if (pe.pe_procargs == 0 || pe.pe_spages == 0) return NULL;
  off = (long) pe.pe_procargs - ((long) pe.pe_vstack << CLICK_SHIFT);
  if (off < 0 || off >= ((long) pe.pe_spages << CLICK_SHIFT)) return NULL;
  frame = ((long) pe.pe_sphys << CLICK_SHIFT) + off;
  cnt = ARGLEN;
  if ((long) cnt > ((long) pe.pe_spages << CLICK_SHIFT) - off)
	cnt = (int) (((long) pe.pe_spages << CLICK_SHIFT) - off);
  if (cnt < 4 || lseek(memfd, (off_t) frame, SEEK_SET) < 0) return NULL;
  if (read(memfd, (char *) stk.c, cnt) != cnt) return NULL;

  nargv = stk.u[0];
  argv0 = stk.u[1];
  if (nargv <= 0 || argv0 < pe.pe_procargs) return NULL;
  off = (long) argv0 - (long) pe.pe_procargs;
  if (off >= cnt) return NULL;

  args = &stk.c[(int) off];
  neos = 0;
  for (cp = args; cp < &stk.c[cnt]; cp++) {
	if (*cp == 0) {
		if (++neos >= nargv) break;
		*cp = ' ';
	}
  }
  if (cp == args) return NULL;
  *cp = 0;
  return args;
}

static void usage()
{
  fprintf(stderr, "Usage: ps [-][aelxc]\n");
  exit(1);
}

int main(argc, argv)
int argc;
char **argv;
{
  struct psinfo psinfo;
  int nr, all = 0, lng = 0, notty = 0, cmdline = 0, ntask;
  unsigned mytty = 0;
  uid_t uid;
  char *opt, cpu[8], pid[8], *cmd;
  unsigned long t;

  for (nr = 1; nr < argc; nr++) {
	opt = argv[nr];
	if (*opt == '-') opt++;
	while (*opt != 0) switch (*opt++) {
	case 'a': all = 1; break;
	case 'e': all = notty = 1; break;
	case 'l':
	case 'f': lng = 1; break;
	case 'x': notty = 1; break;
	case 'c': cmdline = 1; break;
	default: usage();
	}
  }
  uid = getuid();

  if ((memfd = open("/dev/mem", O_RDONLY)) < 0) {
	perror("/dev/mem");
	return 1;
  }
  if (ioctl(memfd, MIOCGPSINFO, (void *) &psinfo) < 0) {
	perror("ps: cannot get the process table sizes");
	return 1;
  }
  ntask = psinfo.nr_tasks;

  printf("%s", lng ? "  F S UID   PID  PPID  PGRP   SZ       RECV TTY  TIME CMD\n"
		     : "  PID TTY  TIME CMD\n");
  for (nr = -ntask; nr < (int) psinfo.nr_procs; nr++) {
	pe.pe_nr = nr;
	if (ioctl(memfd, MIOCGPSENT, (void *) &pe) < 0) {
		perror("ps: MIOCGPSENT");
		return 1;
	}
	if (!pe.pe_used) continue;
	if (!all && pe.pe_euid != uid && pe.pe_ruid != uid) continue;
	if (!notty && majdev(pe.pe_tty) != TTY_MAJ) continue;

	if (pe.pe_pid == 0) sprintf(pid, "(%d)", nr);
	else sprintf(pid, "%d", pe.pe_pid);

	t = (pe.pe_utime + pe.pe_stime) / HZ;
	if (t < 60L * 60) sprintf(cpu, "%2lu:%02lu", t / 60, t % 60);
	else if (t < 100L * 60 * 60) {
		t /= 60;
		sprintf(cpu, "%2luh%02lu", t / 60, t % 60);
	} else sprintf(cpu, "%4luh", t / 3600);

	cmd = pe.pe_name;
	if (pe.pe_state == 'Z') cmd = "<defunct>";
	else if (cmdline && !pe.pe_init) {
		char *a = get_args();
		if (a != NULL) cmd = a;
	}

	if (lng) {
		unsigned kb = (unsigned) (((long) (pe.pe_tpages + pe.pe_dpages
			+ pe.pe_spages) << CLICK_SHIFT) / 1024);
		char recv[12];

		recv[0] = 0;
		if (pe.pe_flags & RECEIVING_F) {
			if (pe.pe_recv == ANY) strcpy(recv, "ANY");
			else sprintf(recv, "%d", pe.pe_recv);
		}
		printf("%3o %c %3u %5s %5d %5d %4u %10s %3s %s %s\n",
			pe.pe_flags, pe.pe_state, pe.pe_euid, pid, pe.pe_ppid,
			pe.pe_pgrp, kb, recv, tname(pe.pe_tty), cpu, cmd);
	} else {
		printf("%5s %3s %s %s\n", pid, tname(pe.pe_tty), cpu, cmd);
	}
  }
  return 0;
}
