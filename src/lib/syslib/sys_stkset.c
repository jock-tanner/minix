#include "syslib.h"

PUBLIC int sys_stkset(proc, base, len)
int proc;			/* process that gets the stack space */
phys_clicks base;		/* first page of the block */
unsigned len;			/* its length in pages, 0 for none */
{
/* The memory manager gives a process a stack space of its own (stackette): the
 * block is at the top of the parameter stack space. Tell the kernel.
 */

  message m;

  m.m1_i1 = proc;
  m.m1_i2 = base;
  m.m1_i3 = len;
  return(_taskcall(SYSTASK, SYS_STKSET, &m));
}
