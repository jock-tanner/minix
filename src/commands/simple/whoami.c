/* whoami - print the current user name 	Author: Terrence W. Holm */

#include <sys/types.h>
#include <pwd.h>
#include <stdlib.h>
#include <unistd.h>
#include <stdio.h>
#include <minix/sepmain.h>

_PROTOTYPE(int main, (void));

int main()
{
  struct passwd *pw_entry;

  pw_entry = getpwuid(geteuid());
  if (pw_entry == NULL) exit(1);
  puts(pw_entry->pw_name);
  return(0);
}

#undef main
int main(int argc, __stack char *__stack *argv0)
{
  return(_umain(argc, _copyargv(argc, argv0)));
}
