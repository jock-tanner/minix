/* System calls for programs with a stack space of their own (A_SEPSTK).
 *
 * The message of such a call is a local, so it goes in the stack space
 * (_sendrec_s). The suffix of a function tells where its pointer arguments
 * point: _s is the stack space for every pointer that is not a path name or
 * otherwise a constant, i.e. the buffer of read_s(). The pointers that are not marked are in the data space.
 *
 * Compiled with -Vk (build.sh): the locals are in the stack space.
 */
#include <lib.h>
#include <minix/syslib.h>
#include <minix/spc.h>
#include <unistd.h>
#include <string.h>
#include <sys/stat.h>
#include <minix/com.h>
#include <sys/ioctl.h>

PUBLIC int _syscall_s(who, syscallnr, msgptr)
int who;
int syscallnr;		/* with the SPC_Pn bits of the pointers in the stack space */
message __stack *msgptr;
{
  int status;

  msgptr->m_type = syscallnr;
  status = _sendrec_s(who, msgptr);
  if (status != 0) msgptr->m_type = status;
  if (msgptr->m_type < 0) {
	errno = -msgptr->m_type;
	return(-1);
  }
  return(msgptr->m_type);
}

PUBLIC ssize_t read_s(fd, buffer, nbytes)
int fd;
void __stack *buffer;		/* in the stack space */
size_t nbytes;
{
  message m;

  m.m1_i1 = fd;
  m.m1_i2 = nbytes;
  m.m1_p1 = (char *) buffer;
  return(_syscall_s(FS, READ | SPC_P1, &m));
}

PUBLIC ssize_t write_s(fd, buffer, nbytes)
int fd;
_CONST void __stack *buffer;	/* in the stack space */
size_t nbytes;
{
  message m;

  m.m1_i1 = fd;
  m.m1_i2 = nbytes;
  m.m1_p1 = (char *) buffer;
  return(_syscall_s(FS, WRITE | SPC_P1, &m));
}

PUBLIC int fstat_s(fd, buffer)
int fd;
struct stat __stack *buffer;	/* in the stack space */
{
  message m;

  m.m1_i1 = fd;
  m.m1_p1 = (char *) buffer;
  return(_syscall_s(FS, FSTAT | SPC_P1, &m));
}

PUBLIC void _loadname_ds(name, msgptr)
_CONST char *name;	/* in the data space */
message __stack *msgptr;
{
/* _loadname() for a message in the stack space. */
  register size_t k;

  k = strlen(name) + 1;
  msgptr->m3_i1 = k;
  msgptr->m3_p1 = (char *) name;
  if (k <= sizeof msgptr->m3_ca1) strcpy(msgptr->m3_ca1, name);
}

PUBLIC int _taskcall_s(who, syscallnr, msgptr)
int who;
int syscallnr;
message __stack *msgptr;
{
  int status;

  msgptr->m_type = syscallnr;
  status = _sendrec_s(who, msgptr);
  if (status != 0) return(status);
  return(msgptr->m_type);
}

PUBLIC int ioctl_s(fd, request, data)
int fd;
int request;
void __stack *data;		/* in the stack space */
{
  message m;

  m.TTY_LINE = fd;
  m.TTY_REQUEST = request;
  m.ADDRESS = (char *) data;
  return(_syscall_s(FS, IOCTL | SPC_P1, &m));
}

/* The names for the library itself, that has the underscore in front of the
 * names of the system calls.
 */
PUBLIC ssize_t _read_s(fd, buffer, nbytes)
int fd;
void __stack *buffer;
size_t nbytes;
{
  return(read_s(fd, buffer, nbytes));
}

PUBLIC ssize_t _write_s(fd, buffer, nbytes)
int fd;
_CONST void __stack *buffer;
size_t nbytes;
{
  return(write_s(fd, buffer, nbytes));
}

PUBLIC int _fstat_s(fd, buffer)
int fd;
struct stat __stack *buffer;
{
  return(fstat_s(fd, buffer));
}

PUBLIC int _ioctl_s(fd, request, data)
int fd;
int request;
void __stack *data;
{
  return(ioctl_s(fd, request, data));
}
