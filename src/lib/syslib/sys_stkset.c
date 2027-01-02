#include "syslib.h"

PUBLIC int sys_stkset(proc, base, len, oroot)
int proc;			/* process that gets the stack space */
phys_clicks base;		/* first page of the block */
unsigned len;			/* its length in pages, 0 for none */
unsigned oroot;			/* the pages of the root of its code, 0: 12 */
{
/* The memory manager gives a process a stack space of its own (stackette): the
 * block is at the top of the parameter stack space. Tell the kernel.
 */

  message m;

  m.m1_i1 = proc;
  m.m1_i2 = base;
  m.m1_i3 = len;
  m.m1_p1 = (char *) oroot;
  return(_taskcall(SYSTASK, SYS_STKSET, &m));
}
