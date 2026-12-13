/* test, [ - evaluate an expression		Written for the Stackette Minix
 *
 * File tests -r -w -x -f -d -c -b -p -s -e -L -h, string tests -z -n,
 * s1 = s2, s1 != s2, s1, integer tests -eq -ne -lt -le -gt -ge, -t fd,
 * and ! -a -o ( ).  As [ the last argument must be ].
 */
#include <sys/types.h>
#include <sys/stat.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <stdio.h>
#include <minix/sepmain.h>

static int ac;
static char **av;
static int ap;

_PROTOTYPE(int main, (int argc, char **argv));
_PROTOTYPE(static int oexp, (void));
_PROTOTYPE(static int aexp, (void));
_PROTOTYPE(static int nexp, (void));
_PROTOTYPE(static int primary, (void));
_PROTOTYPE(static int filetest, (char *op, char *file));

static void synerr(s)
char *s;
{
  fprintf(stderr, "test: %s\n", s);
  exit(2);
}

static int binary(s)
char *s;
{
  return strcmp(s, "=") == 0 || strcmp(s, "!=") == 0 ||
	(s[0] == '-' && strlen(s) == 3 && strchr("enlg", s[1]) != NULL &&
	 strchr("qetw", s[2]) != NULL);
}

static int filetest(op, file)
char *op;
char *file;
{
  static struct stat st;
  int c = op[1];

  if (c == 't') return isatty(atoi(file));
  if (c == 'r') return access(file, R_OK) == 0;
  if (c == 'w') return access(file, W_OK) == 0;
  if (c == 'x') return access(file, X_OK) == 0;
  if (c == 'h' || c == 'L') return 0;	/* no symbolic links */
  if (stat(file, &st) < 0) return 0;
  switch (c) {
	case 'e': return 1;
	case 'f': return S_ISREG(st.st_mode);
	case 'd': return S_ISDIR(st.st_mode);
	case 'c': return S_ISCHR(st.st_mode);
	case 'b': return S_ISBLK(st.st_mode);
	case 'p': return S_ISFIFO(st.st_mode);
	case 's': return st.st_size > 0;
  }
  synerr("unknown operator");
  return 0;
}

static int primary()
{
  char *a, *b, *c;
  int r;
  long x, y;

  if (ap >= ac) synerr("argument expected");
  a = av[ap];
  if (strcmp(a, "(") == 0) {
	ap++;
	r = oexp();
	if (ap >= ac || strcmp(av[ap], ")") != 0) synerr("')' expected");
	ap++;
	return r;
  }
  /* binary operator? */
  if (ap + 1 < ac && binary(av[ap + 1])) {
	if (ap + 2 >= ac) synerr("argument expected");
	b = av[ap + 1];
	c = av[ap + 2];
	ap += 3;
	if (strcmp(b, "=") == 0) return strcmp(a, c) == 0;
	if (strcmp(b, "!=") == 0) return strcmp(a, c) != 0;
	x = atol(a);
	y = atol(c);
	switch (b[1] * 256 + b[2]) {
		case 'e' * 256 + 'q': return x == y;
		case 'n' * 256 + 'e': return x != y;
		case 'l' * 256 + 't': return x < y;
		case 'l' * 256 + 'e': return x <= y;
		case 'g' * 256 + 't': return x > y;
		case 'g' * 256 + 'e': return x >= y;
	}
	synerr("unknown operator");
  }
  if (a[0] == '-' && a[1] != 0 && a[2] == 0 && ap + 1 < ac) {
	b = av[ap + 1];
	ap += 2;
	if (a[1] == 'z') return b[0] == 0;
	if (a[1] == 'n') return b[0] != 0;
	return filetest(a, b);
  }
  ap++;
  return a[0] != 0;
}

static int nexp()
{
  if (ap < ac && strcmp(av[ap], "!") == 0) {
	ap++;
	return !nexp();
  }
  return primary();
}

static int aexp()
{
  int r = nexp();

  while (ap < ac && strcmp(av[ap], "-a") == 0) {
	ap++;
	r = nexp() && r;
  }
  return r;
}

static int oexp()
{
  int r = aexp();

  while (ap < ac && strcmp(av[ap], "-o") == 0) {
	ap++;
	r = aexp() || r;
  }
  return r;
}

int main(argc, argv)
int argc;
char **argv;
{
  int n, r;
  char *p;

  av = argv + 1;
  ac = argc - 1;
  p = strrchr(argv[0], '/');
  p = p == NULL ? argv[0] : p + 1;
  if (strcmp(p, "[") == 0) {
	if (ac < 1 || strcmp(av[ac - 1], "]") != 0) synerr("] missing");
	ac--;
  }
  if (ac == 0) return 1;
  ap = 0;
  r = oexp();
  if (ap != ac) synerr("syntax error");
  return !r;
}

#undef main
int main(int argc, __stack char *__stack *argv0)
{
  return(_umain(argc, _copyargv(argc, argv0)));
}
