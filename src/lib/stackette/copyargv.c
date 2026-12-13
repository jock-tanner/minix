/* argv is built by exec in the stack space (ADDRSPACE.md). A program written
 * for a single space can take a copy of it in the data space with
 *	argv = _copyargv(argc, argv0);
 * Compiled with -Vk.
 */
#include <lib.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

__stack char *__stack *_stkargv;	/* the original, for getopt() */

PUBLIC char **_copyargv(argc, argv)
int argc;
__stack char *__stack *argv;
{
  char **v, *s;
  __stack char *p;
  size_t len, i;

  _stkargv = argv;
  len = 0;
  for (i = 0; i < argc; i++) {
	for (p = argv[i]; *p != 0; p++) len++;
	len++;
  }
  v = (char **) sbrk((argc + 1) * sizeof(char *) + len + 1);
  if (v == (char **) -1) return((char **) 0);
  s = (char *) (v + argc + 1);
  for (i = 0; i < argc; i++) {
	v[i] = s;
	for (p = argv[i]; (*s = *p) != 0; p++) s++;
	s++;
  }
  v[argc] = 0;
  return(v);
}

/* getopt() for an argv in the data space (see <minix/sepmain.h>) */
char *_optarg_d;

PUBLIC int _getopt_d(argc, argv, opts)
int argc;
char **argv;
char *opts;
{
  static int sp = 1;
  int c;
  char *cp;

#define ERR(s, c) if (opterr) { \
	write(2, argv[0], strlen(argv[0])); \
	write(2, s, strlen(s)); \
	write(2, &(c), 1); write(2, "\n", 1); }

  if (sp == 1) {
	if (optind >= argc || argv[optind][0] != '-' || argv[optind][1] == '\0')
		return EOF;
	if (strcmp(argv[optind], "--") == 0) {
		optind++;
		return EOF;
	}
  }
  optopt = c = argv[optind][sp];
  if (c == ':' || (cp = strchr(opts, c)) == NULL) {
	ERR(": illegal option -- ", c);
	if (argv[optind][++sp] == '\0') {
		optind++;
		sp = 1;
	}
	return '?';
  }
  if (*++cp == ':') {
	if (argv[optind][sp + 1] != '\0')
		_optarg_d = &argv[optind++][sp + 1];
	else if (++optind >= argc) {
		ERR(": option requires an argument -- ", c);
		sp = 1;
		return '?';
	} else
		_optarg_d = argv[optind++];
	sp = 1;
  } else {
	if (argv[optind][++sp] == '\0') {
		sp = 1;
		optind++;
	}
	_optarg_d = NULL;
  }
  return c;
}
