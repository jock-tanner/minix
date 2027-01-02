/* herror() - print the message for h_errno, the error of the resolver. */

#include <string.h>
#include <unistd.h>
#include <net/gen/netdb.h>

void herror(s)
const char *s;
{
  static const char *const msg[] = {
	"Resolver Error 0 (no error)",
	"Unknown host",				/* HOST_NOT_FOUND */
	"Host name lookup failure",		/* TRY_AGAIN */
	"Unknown server error",			/* NO_RECOVERY */
	"No address associated with name",	/* NO_DATA */
  };
  const char *m;

  m = h_errno >= 0 && h_errno < sizeof(msg) / sizeof(msg[0]) ?
						msg[h_errno] : "Unknown error";
  if (s != NULL && *s != 0) {
	write(2, s, strlen(s));
	write(2, ": ", 2);
  }
  write(2, m, strlen(m));
  write(2, "\n", 1);
}
