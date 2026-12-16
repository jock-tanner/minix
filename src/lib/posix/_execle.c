/*	execle() - execute with a custom environment	Author: Kees J. Bot
 *								21 Jan 1994
 */
#define nil 0
#define execle _execle
#define execve _execve
#include <unistd.h>
#include <stdarg.h>
#include <stdlib.h>
#include <errno.h>

/* The arguments of the variadic functions live in the stack space, the strings
 * they point to in the data space: gather them in a data space array.
 */
static char **_argv_collect(const char *arg1, va_list ap)
{
	va_list cp;
	char **argv;
	int n = 0, i;

	cp = ap;
	if (arg1 != 0) {
		n = 1;
		while (va_arg(cp, const char *) != 0) n++;
	}
	argv = (char **) malloc((n + 1) * sizeof(char *));
	if (argv == 0) return 0;
	if (n > 0) {
		argv[0] = (char *) arg1;
		for (i = 1; i < n; i++) argv[i] = va_arg(ap, char *);
	}
	argv[n] = 0;
	return argv;
}

int execle(const char *path, const char *arg1, ...)
/* execle("/bin/sh", "sh", "-c", "example", (char *) 0, my_env_array); */
{
	char * const * envp;
	va_list ap;
	char **argv;
	int r, e;

	va_start(ap, arg1);
	argv = _argv_collect(arg1, ap);
	va_end(ap);
	if (argv == 0) { errno = ENOMEM; return -1; }
	va_start(ap, arg1);
	/* Skip the argument array, then the nil. */
	if (arg1 != nil) while (va_arg(ap, const char *) != nil) {}
	envp = va_arg(ap, char * const *);
	va_end(ap);
	r = execve(path, argv, envp);
	e = errno;
	free(argv);
	errno = e;
	return r;
}
