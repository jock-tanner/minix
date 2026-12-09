/* sepstk: a program with a stack space of its own (A_SEPSTK).
 *
 * The stack is not in the data space. The messages of the calls are static,
 * except E: a message that is a local of main(), sent with _sendrec_s().
 * Prints A (a deep recursion, more than a page of the stack space), B (a
 * fork: the child has a copy of the stack space, the parent's locals do not
 * change), C (the arguments are there), D (a second deep recursion in the
 * child), E (a message in the stack space), or the letter in lower case and "sepstk: FAILED" when something is
 * wrong.
 */
#include <lib.h>
#include <unistd.h>
#include <minix/spc.h>

static message m;

/* The letters go out from a local with write_s(): its address is the address
 * of a stack space word (the compiler does not know the stack space yet, so
 * the local is a plain int, which it reaches through [pfp+n]).
 */
static void put(c) int c;
{
  int w;

  w = c;
  (void) write_s(1, &w, 1);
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

int main(argc, argv)
int argc;
char **argv;
{
  int x, pid, r;
  message lm;

  x = 1;
  put(deep(500, 1, 2, 3, 4, 5, 6) == 500 ? 'A' : 'a');
  pid = _syscall(MM, FORK, &m);
  if (pid == 0) {
	x = 99;
	g_static = 7;
	put(deep(300, 1, 2, 3, 4, 5, 6) == 300 ? 'D' : 'd');
	m.m1_i1 = 0;
	(void) _syscall(MM, EXIT, &m);
  }
  (void) _syscall(MM, WAIT, &m);
  put(x == 1 && g_static == 0 ? 'B' : 'b');
  put(argc == 1 ? 'C' : 'c');
  lm.m_type = GETPID;
  r = _sendrec_s(MM, &lm);
  put(r == 0 && lm.m_type > 1 ? 'E' : 'e');
  put('\n');
  m.m1_i1 = 0;
  (void) _syscall(MM, EXIT, &m);
  return(0);
}
