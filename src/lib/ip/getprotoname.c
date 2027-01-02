/* getprotobyname() - find a protocol by its name or an alias, in /etc/protocols
 * (the counterpart of getprotobynumber() in getproto.c).
 */

#include <string.h>
#include <net/gen/netdb.h>

extern int _proto_stayopen;

struct protoent *getprotobyname(name)
const char *name;
{
  register struct protoent *p;
  register char **cp;

  setprotoent(_proto_stayopen);
  while ((p = getprotoent()) != NULL) {
	if (strcmp(p->p_name, name) == 0) break;
	for (cp = p->p_aliases; *cp != NULL; cp++) {
		if (strcmp(*cp, name) == 0) goto found;
	}
  }
found:
  if (!_proto_stayopen) endprotoent();
  return p;
}
