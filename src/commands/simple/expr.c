/* expr - evaluate an expression		Written for the Stackette Minix
 *
 * Operators, lowest precedence first:  |  &  = > >= < <= !=  + -  * / %  :
 * and ( ).  The pattern of ":" is a basic regular expression (. * [] ^ $ and
 * one group \( \)), anchored at the start of the string.
 */
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <minix/sepmain.h>

static char **av;
static int ac, ap;

_PROTOTYPE(int main, (int argc, char **argv));
_PROTOTYPE(static char *orexp, (void));

static void die(s)
char *s;
{
  fprintf(stderr, "expr: %s\n", s);
  exit(2);
}

static char *itoa_s(v)
long v;
{
  char *p = (char *) malloc(16);

  sprintf(p, "%ld", v);
  return p;
}

static int isint(s)
char *s;
{
  if (*s == '-') s++;
  if (*s == 0) return 0;
  while (*s) if (*s < '0' || *s > '9') return 0; else s++;
  return 1;
}

static int truth(s)
char *s;
{
  return !(*s == 0 || (isint(s) && atol(s) == 0));
}

/* basic regular expression matcher */
static char *gstart, *gend;

static char *matchhere();

static int setmatch(p, c)
char *p;
int c;
{
  int neg = 0, ok = 0;

  if (*p == '^') { neg = 1; p++; }
  if (*p == ']') { if (c == ']') ok = 1; p++; }
  while (*p && *p != ']') {
	if (p[1] == '-' && p[2] && p[2] != ']') {
		if (c >= p[0] && c <= p[2]) ok = 1;
		p += 3;
	} else {
		if (c == *p) ok = 1;
		p++;
	}
  }
  return ok != neg;
}

static char *setend(p)
char *p;
{
  if (*p == '^') p++;
  if (*p == ']') p++;
  while (*p && *p != ']') p++;
  return *p ? p + 1 : p;
}

static char *matchhere(re, s)
char *re, *s;
{
  char *next, *r;
  int star, any, c;

  for (;;) {
	if (*re == 0) return s;
	if (re[0] == '\\' && re[1] == '(') { gstart = s; re += 2; continue; }
	if (re[0] == '\\' && re[1] == ')') { gend = s; re += 2; continue; }
	if (re[0] == '$' && re[1] == 0) return *s == 0 ? s : NULL;
	any = 0;
	if (*re == '[') {
		next = setend(re + 1);
	} else if (re[0] == '\\' && re[1]) {
		next = re + 2;
	} else {
		next = re + 1;
		any = *re == '.';
	}
	star = *next == '*';
	{
		char *p;
		int n = 0;

		/* count how many characters the item can match */
		p = s;
		for (;;) {
			c = *p;
			if (c == 0) break;
			if (*re == '[') { if (!setmatch(re + 1, c)) break; }
			else if (re[0] == '\\') { if (c != re[1]) break; }
			else if (!any && c != *re) break;
			p++;
			n++;
			if (!star) break;
		}
		if (!star) {
			if (n == 0) return NULL;
			s = p;
			re = next;
			continue;
		}
		for (; ; p--) {
			r = matchhere(next + 1, p);
			if (r != NULL) return r;
			if (p == s) break;
		}
		return NULL;
	}
  }
}

static char *match(s, re)
char *s, *re;
{
  char *e, *r;
  int hasgroup = strstr(re, "\\(") != NULL;

  if (*re == '^') re++;
  gstart = gend = NULL;
  e = matchhere(re, s);
  if (hasgroup) {
	if (e == NULL || gstart == NULL || gend == NULL) return "";
	r = (char *) malloc(gend - gstart + 1);
	memcpy(r, gstart, gend - gstart);
	r[gend - gstart] = 0;
	return r;
  }
  return itoa_s(e == NULL ? 0L : (long) (e - s));
}

static char *primary()
{
  char *r;

  if (ap >= ac) die("syntax error");
  if (strcmp(av[ap], "(") == 0) {
	ap++;
	r = orexp();
	if (ap >= ac || strcmp(av[ap], ")") != 0) die("syntax error");
	ap++;
	return r;
  }
  return av[ap++];
}

static char *matchexp()
{
  char *l = primary(), *r;

  while (ap < ac && strcmp(av[ap], ":") == 0) {
	ap++;
	r = primary();
	l = match(l, r);
  }
  return l;
}

static void needint(a, b)
char *a, *b;
{
  if (!isint(a) || !isint(b)) die("non-numeric argument");
}

static char *mulexp()
{
  char *l = matchexp(), *r, *op;
  long x, y;

  while (ap < ac && (strcmp(av[ap], "*") == 0 || strcmp(av[ap], "/") == 0 ||
			strcmp(av[ap], "%") == 0)) {
	op = av[ap++];
	r = matchexp();
	needint(l, r);
	x = atol(l);
	y = atol(r);
	if (*op != '*' && y == 0) die("division by zero");
	l = itoa_s(*op == '*' ? x * y : *op == '/' ? x / y : x % y);
  }
  return l;
}

static char *addexp()
{
  char *l = mulexp(), *r, *op;

  while (ap < ac && (strcmp(av[ap], "+") == 0 || strcmp(av[ap], "-") == 0)) {
	op = av[ap++];
	r = mulexp();
	needint(l, r);
	l = itoa_s(*op == '+' ? atol(l) + atol(r) : atol(l) - atol(r));
  }
  return l;
}

static char *cmpexp()
{
  char *l = addexp(), *r, *op;
  int c;

  while (ap < ac && (strcmp(av[ap], "=") == 0 || strcmp(av[ap], "!=") == 0 ||
	strcmp(av[ap], "<") == 0 || strcmp(av[ap], "<=") == 0 ||
	strcmp(av[ap], ">") == 0 || strcmp(av[ap], ">=") == 0)) {
	op = av[ap++];
	r = addexp();
	if (isint(l) && isint(r))
		c = atol(l) < atol(r) ? -1 : atol(l) > atol(r);
	else
		c = strcmp(l, r);
	switch (op[0] == '!' ? 'n' : op[0]) {
		case '=': c = c == 0; break;
		case 'n': c = c != 0; break;
		case '<': c = op[1] ? c <= 0 : c < 0; break;
		default: c = op[1] ? c >= 0 : c > 0; break;
	}
	l = itoa_s((long) c);
  }
  return l;
}

static char *andexp()
{
  char *l = cmpexp(), *r;

  while (ap < ac && strcmp(av[ap], "&") == 0) {
	ap++;
	r = cmpexp();
	if (!truth(l) || !truth(r)) l = "0";
  }
  return l;
}

static char *orexp()
{
  char *l = andexp(), *r;

  while (ap < ac && strcmp(av[ap], "|") == 0) {
	ap++;
	r = andexp();
	if (!truth(l)) l = r;
  }
  return l;
}

int main(argc, argv)
int argc;
char **argv;
{
  char *r;

  av = argv + 1;
  ac = argc - 1;
  if (ac == 0) die("syntax error");
  r = orexp();
  if (ap != ac) die("syntax error");
  puts(r);
  return !truth(r);
}

#undef main
int main(int argc, __stack char *__stack *argv0)
{
  return(_umain(argc, _copyargv(argc, argv0)));
}
