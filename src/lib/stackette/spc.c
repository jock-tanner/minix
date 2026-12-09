/* System calls for programs with a stack space of their own (A_SEPSTK).
 *
 * The message of such a call is a local, so it goes in the stack space
 * (_sendrec_s). The suffix of a function tells where its pointer arguments
 * point: _s is the stack space for every pointer that is not a path name or
 * otherwise a constant, i.e. the buffer of read_s(), the struct stat of
 * stat_s(). The pointers that are not marked are in the data space.
 */
#include <lib.h>
#include <minix/spc.h>
#include <unistd.h>
#include <string.h>
#include <sys/stat.h>

/* The system call with a local message. This is a macro and not a function
 * (_syscall_s(who, nr, &m)) because a function would have to reach the message
 * through a pointer, and until the compiler has `__stack` pointers it knows
 * only data-space pointers; a local it reaches by name is in the stack space.
 */
#define SYSCALL_S(who, nr, m, res) \
  do { \
	int _st; \
	(m).m_type = (nr); \
	_st = _sendrec_s((who), &(m)); \
	if (_st != 0) (m).m_type = _st; \
	if ((m).m_type < 0) { errno = -(m).m_type; (res) = -1; } \
	else (res) = (m).m_type; \
  } while (0)

PUBLIC ssize_t read_s(fd, buffer, nbytes)
int fd;
void *buffer;		/* in the stack space */
size_t nbytes;
{
  message m;
  int r;

  m.m1_i1 = fd;
  m.m1_i2 = nbytes;
  m.m1_p1 = (char *) buffer;
  SYSCALL_S(FS, READ | SPC_P1, m, r);
  return(r);
}

PUBLIC ssize_t write_s(fd, buffer, nbytes)
int fd;
_CONST void *buffer;	/* in the stack space */
size_t nbytes;
{
  message m;
  int r;

  m.m1_i1 = fd;
  m.m1_i2 = nbytes;
  m.m1_p1 = (char *) buffer;
  SYSCALL_S(FS, WRITE | SPC_P1, m, r);
  return(r);
}

PUBLIC int fstat_s(fd, buffer)
int fd;
struct stat *buffer;	/* in the stack space */
{
  message m;
  int r;

  m.m1_i1 = fd;
  m.m1_p1 = (char *) buffer;
  SYSCALL_S(FS, FSTAT | SPC_P1, m, r);
  return(r);
}

PUBLIC int stat_s(name, buffer)
_CONST char *name;	/* in the data space */
struct stat *buffer;	/* in the stack space */
{
  message m;
  int r;

  m.m1_i1 = strlen(name) + 1;
  m.m1_p1 = (char *) name;
  m.m1_p2 = (char *) buffer;
  SYSCALL_S(FS, STAT | SPC_P2, m, r);
  return(r);
}
