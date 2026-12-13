/* For a utility that takes its argv in the data space: put
 *	#include <minix/sepmain.h>
 * after the other includes and the lines of SEPMAIN.txt at the end of the file
 * (see the other utilities). main() is renamed _umain(); the real main gets
 * argv from exec in the stack space and passes a data space copy to _umain().
 */
#ifndef _MINIX_SEPMAIN_H
#define _MINIX_SEPMAIN_H
#include <unistd.h>
#define main _umain
/* getopt() on the data space argv */
extern char *_optarg_d;
_PROTOTYPE(int _getopt_d, (int _argc, char **_argv, char *_opts));
#define getopt _getopt_d
#define optarg _optarg_d
#endif
