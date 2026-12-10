/* System calls for programs with a stack space of their own (A_SEPSTK).
 *
 * The message of such a call is a local, so it goes in the stack space
 * (_sendrec_s). The suffix of a function tells where its pointer arguments
 * point: _s is the stack space for every pointer that is not a path name or
 * otherwise a constant, i.e. the buffer of read_s(), the struct stat of
 * stat_s(). The pointers that are not marked are in the data space.
 *
 * Compiled with -Vk (build.sh): the locals are in the stack space.
 */
#include <lib.h>
#include <minix/spc.h>
#include <unistd.h>
#include <string.h>
#include <sys/stat.h>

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

PUBLIC int stat_s(name, buffer)
_CONST char *name;	/* in the data space */
struct stat __stack *buffer;	/* in the stack space */
{
  message m;

  m.m1_i1 = strlen(name) + 1;
  m.m1_p1 = (char *) name;
  m.m1_p2 = (char *) buffer;
  return(_syscall_s(FS, STAT | SPC_P2, &m));
}
