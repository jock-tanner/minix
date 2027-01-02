/* MIOCGPSENT of the memory driver: one process for ps(1), made from the
 * kernel's own table and from those of MM and FS. The tables of MM and FS are
 * in their data spaces, at the addresses they told the driver in
 * MIOCSPSINFO, so they are copied from there.
 */

#include "kernel.h"
#include <limits.h>
#include <signal.h>
#include <sys/types.h>
#include <minix/com.h>
#include <sys/ioc_memory.h>
#include "proc.h"

#undef EXTERN
#define EXTERN extern
#include "../mm/mproc.h"
#include "../fs/fproc.h"

#if (CHIP == STACKETTE)

#define PS_ARGLEN 256	/* at most, it is what ps(1) shows */

/* The static buffers are for vir_copy: it wants addresses in the data space. */
PRIVATE struct psent pe;
PRIVATE struct mproc mp;
PRIVATE struct fproc fp;

FORWARD _PROTOTYPE( int is_init, (struct proc *rp) );

PRIVATE int is_init(rp)
struct proc *rp;
{
  return rp->p_name[0] == 'I' && rp->p_name[1] == 'N' && rp->p_name[2] == 'I'
	&& rp->p_name[3] == 'T' && rp->p_name[4] == 0;
}

PUBLIC int do_psent(m_ptr, psinfo)
message *m_ptr;
struct psinfo *psinfo;
{
  struct proc *rp;
  int nr, i, init_nr, user, k;

  if (vir_copy(m_ptr->PROC_NR, (vir_bytes) m_ptr->ADDRESS,
		MEM, (vir_bytes) &pe, sizeof(pe)) != OK) return(EFAULT);
  nr = pe.pe_nr;
  if (nr < -NR_TASKS || nr >= NR_PROCS) return(EINVAL);
  rp = proc_addr(nr);

  /* The lowest number that is a user process: the one of INIT. */
  init_nr = NR_PROCS;
  for (i = FS_PROC_NR; i < NR_PROCS; i++)
	if (is_init(proc_addr(i))) { init_nr = i; break; }
  user = nr >= init_nr;

  pe.pe_used = 0;
  mp.mp_flags = 0;
  fp.fp_suspended = NOT_SUSPENDED;
  if (nr >= 0) {
	if (psinfo->mproc == 0 || vir_copy(MM_PROC_NR,
		psinfo->mproc + (vir_bytes) nr * sizeof(mp), MEM,
		(vir_bytes) &mp, sizeof(mp)) != OK) mp.mp_flags = 0;
	if (psinfo->fproc != 0 && vir_copy(FS_PROC_NR,
		psinfo->fproc + (vir_bytes) nr * sizeof(fp), MEM,
		(vir_bytes) &fp, sizeof(fp)) != OK)
			fp.fp_suspended = NOT_SUSPENDED;
  }
  if (rp->p_priority != PPRI_NONE || (mp.mp_flags & IN_USE)) {
	pe.pe_used = 1;
	for (k = 0; k < sizeof(pe.pe_name); k++) pe.pe_name[k] = rp->p_name[k];
	pe.pe_init = !user;
	pe.pe_flags = rp->p_flags;
	pe.pe_mflags = 0;
	pe.pe_ftask = 0;
	pe.pe_tty = 0;
	pe.pe_pid = pe.pe_ppid = pe.pe_pgrp = 0;
	pe.pe_ruid = pe.pe_euid = 0;
	pe.pe_procargs = 0;
	pe.pe_argphys = 0;
	pe.pe_arglen = 0;
	if (user) {
		pe.pe_tty = fp.fp_tty;
		pe.pe_ftask = fp.fp_task;
		pe.pe_ruid = mp.mp_realuid;
		pe.pe_euid = mp.mp_effuid;
		pe.pe_pid = mp.mp_pid;
		pe.pe_pgrp = mp.mp_procgrp;
		pe.pe_mflags = mp.mp_flags;
		pe.pe_procargs = mp.mp_procargs;
		if (mp.mp_procargs != 0 && !(mp.mp_flags & ZOMBIE)) {
			/* the arguments are in the stack, wherever it is */
			int seg = rp->p_slen != 0 ? S : D;
			unsigned n = PS_ARGLEN;

			while (n > 0 && umap(rp, seg, mp.mp_procargs, n) == 0)
				n--;
			if (n > 0) {
				pe.pe_argphys = umap(rp, seg, mp.mp_procargs, n);
				pe.pe_arglen = n;
			}
		}
		pe.pe_ppid = 0;
		if (mp.mp_parent >= 0 && mp.mp_parent < NR_PROCS &&
				psinfo->mproc != 0) {
			/* The pid of the parent: mp_pid of its slot. */
			static struct mproc par;

			if (vir_copy(MM_PROC_NR, psinfo->mproc +
				(vir_bytes) mp.mp_parent * sizeof(par), MEM,
				(vir_bytes) &par, sizeof(par)) == OK)
					pe.pe_ppid = par.mp_pid;
		}
		if (mp.mp_flags & ZOMBIE) pe.pe_state = 'Z';
		else if (mp.mp_flags & STOPPED) pe.pe_state = 'T';
		else if (rp->p_flags == 0) pe.pe_state = 'R';
		else if ((mp.mp_flags & (WAITING | PAUSED | SIGSUSPENDED)) ||
				fp.fp_suspended == SUSPENDED) pe.pe_state = 'S';
		else pe.pe_state = 'W';
	} else {
		pe.pe_state = rp->p_flags == 0 ? 'R' : 'W';
	}
	pe.pe_recv = rp->p_getfrom;
	pe.pe_utime = rp->user_time;
	pe.pe_stime = rp->sys_time;
	pe.pe_tpages = rp->p_map[T].mem_len;
	pe.pe_dpages = rp->p_map[D].mem_len;
	pe.pe_spages = rp->p_map[S].mem_len;
	pe.pe_vstack = rp->p_map[S].mem_vir;
	pe.pe_sphys = rp->p_map[S].mem_phys;
  }
  if (vir_copy(MEM, (vir_bytes) &pe, m_ptr->PROC_NR,
		(vir_bytes) m_ptr->ADDRESS, sizeof(pe)) != OK) return(EFAULT);
  return(OK);
}

#endif /* CHIP == STACKETTE */
