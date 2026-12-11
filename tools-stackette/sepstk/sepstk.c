/* sepstk: a program with a stack space of its own (A_SEPSTK), compiled with
 * -Vk: the locals and the parameters are in the stack space, a pointer to one
 * is a pointer to the stack space (__stack), and every system call here
 * takes its messages and buffers from there.
 *
 * Prints A (a deep recursion, more than a page of the stack space), B (a
 * fork: the child has a copy of the stack space, the parent's locals do not
 * change), C (the arguments are there), D (a second deep recursion in the
 * child), E (a message in the stack space), F (fstat into a struct stat on
 * the stack), G (the path name is in the data space, the result in the
 * stack space), H (locals of structures, arrays and pointers reach the right
 * space), or the letter in lower case when something is wrong.
 */
#include <lib.h>
#include <unistd.h>
#include <string.h>
#include <stdio.h>
#include <errno.h>
#include <sys/stat.h>
#include <minix/spc.h>

static void put(c) int c;
{
  char buf[2];

  buf[0] = c;
  (void) write_s(1, buf, 1);
}

static int deep(n, a, b, c, d, e, f)
int n, a, b, c, d, e, f;
{
  int g, h, i, j;

  g = a + b; h = c + d; i = e + f; j = g + h + i;
  if (n == 0) return(0);
  return(1 + deep(n - 1, g, h, i, j, a, b));
}

static int g_static;

struct pt { int x; char c; int arr[3]; };

static int fill(p, n)
struct pt __stack *p;
int n;
{
  int i;

  p->x = n;
  p->c = 'q';
  for (i = 0; i < 3; i++) p->arr[i] = n * i;
  return(p->arr[2]);
}

extern char **environ;

int main(argc, argv)
int argc;
char **argv;
{
  int x, pid, i, sum;
  message m;
  struct stat st;
  struct pt pt, pt2;
  __stack int *ip;

  x = 1;
  put(deep(500, 1, 2, 3, 4, 5, 6) == 500 ? 'A' : 'a');
  pid = _syscall_s(MM, FORK, &m);
  if (pid == 0) {
	x = 99;
	g_static = 7;
	put(deep(300, 1, 2, 3, 4, 5, 6) == 300 ? 'D' : 'd');
	m.m1_i1 = 0;
	(void) _syscall_s(MM, EXIT, &m);
  }
  (void) _syscall_s(MM, WAIT, &m);
  put(x == 1 && g_static == 0 ? 'B' : 'b');
  put(argc == 1 ? 'C' : 'c');
  m.m_type = GETPID;
  put(_sendrec_s(MM, &m) == 0 && m.m_type > 1 ? 'E' : 'e');
  put(fstat(1, &st) == 0 && st.st_mode != 0 ? 'F' : 'f');
  put(stat("/", &st) == 0 && S_ISDIR(st.st_mode) ? 'G' : 'g');
  pt2.x = 0;
  sum = fill(&pt, 7);			/* 14 */
  pt2 = pt;				/* a struct copy within the stack */
  ip = pt2.arr;
  for (i = 0; i < 3; i++) sum += *ip++;	/* 0 + 7 + 14 */
  put(sum == 35 && pt2.c == 'q' && pt2.x == 7 ? 'H' : 'h');
  {
	char sb[32], word[16];
	unsigned ua, ub;
	int n;
	double dv;
	static char dword[16];
	static int gi;

	strcpy(sb, "12 hello 0x1f 2.5 world 77");
	ua = ub = 0;
	dv = 0;
	n = sscanf(sb, "%Sd %Ss %Sx %Slf %s %d", &ua, word, &ub, &dv,
							dword, &gi);
	put(n == 6 && ua == 12 && ub == 31 && word[0] == 'h' && word[4] == 'o' &&
	    word[5] == 0 && dv == 2.5 && dword[0] == 'w' && gi == 77 ? 'J' : 'j');
  }
  pid = _syscall_s(MM, FORK, &m);
  if (pid == 0) {
	char pth[16], a0[8], a1[8];
	__stack char *av[3];

	strcpy(pth, "/bin/echo");
	strcpy(a0, "echo");
	strcpy(a1, "I");
	av[0] = a0;
	av[1] = a1;
	av[2] = 0;
	execve(pth, av, environ);
	put('i');
	put('0' + errno);
	m.m1_i1 = 1;
	(void) _syscall_s(MM, EXIT, &m);
  }
  (void) _syscall_s(MM, WAIT, &m);
  put('\n');
  m.m1_i1 = 0;
  (void) _syscall_s(MM, EXIT, &m);
  return(0);
}
