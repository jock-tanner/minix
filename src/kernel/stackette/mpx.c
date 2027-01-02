/* The system context of the Stackette: the loop that Minix's mpx.s is. The
 * kernel proper (proc.c, system.c, the interrupt handlers) runs here, in a
 * coroutine around `reti`: ctxrun() resumes the user context, which is a task
 * or a process, and returns when that traps, faults or is interrupted. The
 * system context is never interrupted, so none of the kernel's critical
 * regions needs a lock against it.
 *
 * Trap 1, 2, 3: send, receive, sendrec (the SEND, RECEIVE, BOTH of Minix);
 * 4: a service of the system context for a task; 32, 33: setjmp, longjmp.
 * The result of a trap is pushed on the parameter stack of the caller.
 */

#include "../kernel.h"
#include <signal.h>
#include <unistd.h>
#include <minix/callnr.h>
#include <minix/com.h>
#include "../proc.h"
#include "stackette.h"

PRIVATE struct proc *loaded;	/* the process whose map is in the user MMU */

FORWARD _PROTOTYPE( void loadmap, (struct proc *rp)			);
FORWARD _PROTOTYPE( void ovl_window, (struct proc *rp)			);
FORWARD _PROTOTYPE( void interrupt_entry, (int irq)			);
FORWARD _PROTOTYPE( void fault_entry, (struct proc *rp, int f)		);
FORWARD _PROTOTYPE( void trap_entry, (struct proc *rp, int n)		);
FORWARD _PROTOTYPE( void do_kcall, (struct proc *rp)			);
FORWARD _PROTOTYPE( void do_setjmp, (struct proc *rp)			);
FORWARD _PROTOTYPE( void do_longjmp, (struct proc *rp)			);
FORWARD _PROTOTYPE( void upush, (struct proc *rp, unsigned v)		);
FORWARD _PROTOTYPE( void do_ovlcall, (struct proc *rp)			);
FORWARD _PROTOTYPE( void do_ovlret, (struct proc *rp)			);
FORWARD _PROTOTYPE( void do_winmap, (struct proc *rp)			);
FORWARD _PROTOTYPE( void ovl_prune, (struct proc *rp, unsigned rsp)	);

/*===========================================================================*
 *				window					     *
 *===========================================================================*/
PRIVATE unsigned *window(w, page)
int w;
unsigned page;
{
/* Make the window w a view of the physical page. */
  SMMU(SP_DATA, w) = page;
  return(WINDOW(w));
}

/*===========================================================================*
 *				uread, uwrite				     *
 *===========================================================================*/
PRIVATE unsigned *uword(rp, addr)
struct proc *rp;
vir_bytes addr;
{
/* The place of the word at the virtual address (in the data space) of a
 * process, seen through a window; NULL if it is not mapped. This is umap for
 * one word without the long arithmetic: a click is a page.
 */
  struct mem_map *mp = &rp->p_map[D];
  unsigned vc = addr >> PAGE_SHIFT;

  if (rp->p_slen != 0) {
	/* a separate stack space: the words of the parameter stack are in it */
	if ((addr & 1) != 0 || vc < 16 - rp->p_slen) return((unsigned *) NULL);
	return(window(WIN_USER, rp->p_sbase + (vc - (16 - rp->p_slen))) +
					((addr & (PAGE_SIZE - 1)) >> 1));
  }
  if ((addr & 1) != 0 || vc < mp->mem_vir || vc - mp->mem_vir >= mp->mem_len)
	return((unsigned *) NULL);
  return(window(WIN_USER, mp->mem_phys + (vc - mp->mem_vir)) +
					((addr & (PAGE_SIZE - 1)) >> 1));
}

PRIVATE unsigned *dword(rp, addr)
struct proc *rp;
vir_bytes addr;
{
/* The place of the word at the address in the data space, also of a process
 * with a separate stack space: the jump buffer of setjmp is there.
 */
  struct mem_map *mp = &rp->p_map[D];
  unsigned vc = addr >> PAGE_SHIFT;

  if ((addr & 1) != 0 || vc < mp->mem_vir || vc - mp->mem_vir >= mp->mem_len)
	return((unsigned *) NULL);
  return(window(WIN_USER, mp->mem_phys + (vc - mp->mem_vir)) +
					((addr & (PAGE_SIZE - 1)) >> 1));
}

PUBLIC unsigned uread(rp, addr)
struct proc *rp;
vir_bytes addr;
{
/* The word at the virtual address (in the data space) of a process; 0xffff
 * if it is not mapped.
 */
  unsigned *w = uword(rp, addr);

  return(w == NULL ? 0xffff : *w);
}

PUBLIC int uwrite(rp, addr, value)
struct proc *rp;
vir_bytes addr;
reg_t value;
{
  unsigned *w;
  struct kc_w kw;

  if (!in_kernel) {
	/* a task: the windows are the system context's */
	kw.proc_nr = proc_number(rp);
	kw.addr = addr;
	kw.value = value;
	(void) kcall(KC_UWRITE, &kw);
	return(kw.result);
  }
  if ((w = uword(rp, addr)) == NULL) return(EFAULT);
  *w = value;
  return(OK);
}

/*===========================================================================*
 *				rread, rpush				     *
 *===========================================================================*/
PUBLIC unsigned rread(rp, rsp)
struct proc *rp;
unsigned rsp;
{
/* The word at rsp of the return stack of a process. */
  unsigned *w = window(WIN_USER, rp->p_rpage);

  return(w[(rsp & (PAGE_SIZE - 1)) >> 1]);
}

PUBLIC int rpush(rp, value)
struct proc *rp;
reg_t value;
{
/* Push on the return stack of a process (not running). */
  unsigned *w;
  struct kc_w kw;

  if (!in_kernel) {
	kw.proc_nr = proc_number(rp);
	kw.value = value;
	(void) kcall(KC_RPUSH, &kw);
	return(kw.result);
  }
  w = window(WIN_USER, rp->p_rpage);

  rp->p_reg.rsp -= 2;
  w[(rp->p_reg.rsp & (PAGE_SIZE - 1)) >> 1] = value;
  return(OK);
}

PRIVATE void rwrite(rp, rsp, value)
struct proc *rp;
unsigned rsp, value;
{
  unsigned *w = window(WIN_USER, rp->p_rpage);

  w[(rsp & (PAGE_SIZE - 1)) >> 1] = value;
}

/*===========================================================================*
 *				upush					     *
 *===========================================================================*/
PRIVATE void upush(rp, v)
struct proc *rp;
unsigned v;
{
/* The result of a system call goes on the parameter stack of the caller. */
  rp->p_reg.sp -= 2;
  (void) uwrite(rp, rp->p_reg.sp, v);
}

/*===========================================================================*
 *				alloc_segments				     *
 *===========================================================================*/
PUBLIC void alloc_segments(rp)
register struct proc *rp;
{
/* Called by main() and do_newmap(). The map goes to the user MMU when the
 * process runs; what it needs besides is the page of its return stack.
 */
  rp->p_rpage = RSTACK_POOL + NR_TASKS + proc_number(rp);
  if (rp == loaded) loaded = NIL_PROC;
}

/*===========================================================================*
 *				win_page, win_changed			     *
 *===========================================================================*/
PUBLIC phys_clicks win_page(rp, vpage)
struct proc *rp;
unsigned vpage;
{
/* The physical page that the page vpage of the data space of a process shows:
 * a page of the pool if it is in the window and mapped there, or its own.
 */
  unsigned s = vpage - rp->p_wbase;

  if (rp->p_wn != 0 && vpage >= rp->p_wbase && s < rp->p_wn
					&& rp->p_win[s] != WIN_OWN)
	return(rp->p_pool + rp->p_win[s]);
  return(rp->p_map[D].mem_phys + (vpage - rp->p_map[D].mem_vir));
}

PUBLIC void win_changed(rp)
struct proc *rp;
{
/* The pool or the window of the process are new: its map has to be loaded. */
  if (rp == loaded) loaded = NIL_PROC;
}

/*===========================================================================*
 *				ovl_window				     *
 *===========================================================================*/
PRIVATE void ovl_window(rp)
struct proc *rp;
{
/* Map the overlay p_obank of the process in the code window of the user MMU. */
  register unsigned i, phys, root, win;

  root = OVL_ROOT(rp);
  win = OVL_WIN(rp);
  phys = rp->p_map[T].mem_phys + root + rp->p_obank * win;
  for (i = 0; i < win; i++) UMMU(SP_CODE, root + i) = phys + i;
}

/*===========================================================================*
 *				loadmap					     *
 *===========================================================================*/
PRIVATE void loadmap(rp)
struct proc *rp;
{
/* Fill the user MMU from the memory map of the process: the text at the
 * virtual address 0 of the code space, the data and the stack at 0 of the data
 * space and the parameter stack space, the return stack page; what is not
 * mapped refuses every access. A task also sees the peripherals.
 */
  register unsigned *code = (unsigned *) &UMMU(SP_CODE, 0);
  register unsigned *rstack = (unsigned *) &UMMU(SP_RSTACK, 0);
  register unsigned *pstack = (unsigned *) &UMMU(SP_PSTACK, 0);
  register unsigned *data = (unsigned *) &UMMU(SP_DATA, 0);
  register unsigned i, n, phys;

  /* the runs of page numbers and of the refusal are written by string
   * instructions (klib.s) */
  n = rp->p_map[T].mem_len;
  phys = rp->p_map[T].mem_phys;
  if (n > 16) {
	/* overlays: the root, and the overlay of the window */
	fillw(code, NOMEM_PAGE, 16);
	seqw(code, phys, OVL_ROOT(rp));
	ovl_window(rp);
  } else {
	seqw(code, phys, n);
	fillw(code + n, NOMEM_PAGE, 16 - n);
  }
  n = rp->p_map[D].mem_len;
  if (n > 16) n = 16;
  phys = rp->p_map[D].mem_phys;
  seqw(data, phys, n);
  seqw(pstack, phys, n);
  fillw(data + n, NOMEM_PAGE, 16 - n);
  fillw(pstack + n, NOMEM_PAGE, 16 - n);
  if (rp->p_slen != 0) {
	/* a stack space of its own, at the top; the rest refuses every access */
	fillw(pstack, NOMEM_PAGE, 16 - rp->p_slen);
	seqw(pstack + 16 - rp->p_slen, rp->p_sbase, rp->p_slen);
  }
  for (i = 0; i < rp->p_wn; i++)
	if (rp->p_win[i] != WIN_OWN)
		data[rp->p_wbase + i] = rp->p_pool + rp->p_win[i];
  fillw(rstack, NOMEM_PAGE, 15);
  rstack[15] = rp->p_rpage;
  if (istaskp(rp)) data[15] = PERIPH_PAGE;
  loaded = rp;
}

/*===========================================================================*
 *				restart					     *
 *===========================================================================*/
PUBLIC void restart()
{
/* The loop of the system context: run the process that proc.c has chosen until
 * it traps, faults or is interrupted, and deal with that. Never returns.
 */
  struct proc *rp;
  unsigned *regs;
  int i, id;

  for (;;) {
	if (held_head != NIL_PROC) unhold();	/* flush the held-up interrupts */
	rp = proc_ptr;
	regs = (unsigned *) &rp->p_reg;
	copyw((unsigned *) &CTX(0), regs, NR_CTX_REGS);
	if (loaded != rp) loadmap(rp);
	in_kernel = FALSE;
	PERIPH(0xf00a) = kernel_mask;	/* the lines that are open */
	ctxrun();
	in_kernel = TRUE;
	id = CTXID;
	regs = (unsigned *) &rp->p_reg;
	copyw(regs, (unsigned *) &CTX(0), NR_CTX_REGS);

	switch (id >> 6) {
	case ID_IRQ:	interrupt_entry(id & 63);	break;
	case ID_TRAP:	trap_entry(rp, id & 63);	break;
	case ID_FAULT:	fault_entry(rp, id & 63);	break;
	default:	panic("bad context id", id);
	}
  }
}

/*===========================================================================*
 *				interrupt_entry				     *
 *===========================================================================*/
PRIVATE void interrupt_entry(irq)
int irq;
{
/* A hardware interrupt. The line is closed while its handlers run, and opens
 * again when every handler has finished with it (the others later, through
 * enable_irq()).
 */
  kernel_mask &= ~(1 << irq);
  if ((unsigned) irq >= NR_IRQ_VECTORS || irq_hooks[irq] == NULL) return;
  intr_handle(irq_hooks[irq]);
  if (irq_actids[irq] == 0) kernel_mask |= 1 << irq;
}

/*===========================================================================*
 *				fault_entry				     *
 *===========================================================================*/
PRIVATE void fault_entry(rp, f)
struct proc *rp;
int f;
{
/* An exception of the process: a signal to it, unless it is a task. */
  int sig;

  switch (f) {
  case 0:	sig = SIGILL;	break;
  case 4:	sig = SIGFPE;	break;
  default:	sig = SIGSEGV;	break;
  }
  if (!isuserp(rp)) {
	printf("\nfault %d of %s at %x, address %x\n", f, rp->p_name,
						rp->p_reg.pc, PERIPH(0xf032));
	panic("exception in a system process", NO_NUM);
  }
  printf("\nfault %d of %s at %x, address %x\n", f, rp->p_name,
					rp->p_reg.pc, PERIPH(0xf032));
  cause_sig(proc_number(rp), sig);
}

/*===========================================================================*
 *				trap_entry				     *
 *===========================================================================*/
PRIVATE void trap_entry(rp, n)
struct proc *rp;
int n;
{
  unsigned pfp, a, b;
  int r;

  switch (n) {
  case SEND:
  case RECEIVE:
  case BOTH:
  case SEND | MSG_STK:
  case RECEIVE | MSG_STK:
  case BOTH | MSG_STK:
	pfp = rp->p_reg.fp;
	a = uread(rp, pfp);
	b = uread(rp, pfp + 2);
	if (a == 0xffff && b == 0xffff) {
		r = EFAULT;
	} else {
		r = sys_call(n, (int) a, (message *) b);
	}
	upush(rp, r);
	break;
  case TRAP_OVLCALL:	do_ovlcall(rp);		break;
  case TRAP_OVLRET:	do_ovlret(rp);		break;
  case TRAP_WINMAP:	do_winmap(rp);		break;
  case TRAP_KCALL:	do_kcall(rp);		break;
  case TRAP_SETJMP:	do_setjmp(rp);		break;
  case TRAP_LONGJMP:	do_longjmp(rp);		break;
  default:
	upush(rp, E_BAD_FCN);
  }
}

/*===========================================================================*
 *				do_ovlcall, do_ovlret			     *
 *===========================================================================*/
/* A function in an overlay is called through a stub in the root: the stub is
 * the instruction `trap $OVLCALL` followed by three words, the overlay, the
 * address of the function in the window, and the address of the stub that
 * does the return (`trap $OVLRET`). The call that got to the stub has pushed
 * its return address: the kernel keeps it, puts the address of the return
 * stub in its place, and goes on in the function, with its overlay mapped. The
 * return stub brings the overlay of the caller and the return address back.
 * Nothing is left on the stacks, the function sees a call that went straight
 * to it. A call to the root, or in the same overlay, needs none of this.
 */
PRIVATE unsigned cread(rp, addr)
struct proc *rp;
unsigned addr;
{
/* A word of the root, in the code space of a process. */
  unsigned *w;

  if (addr >= OVL_ROOT(rp) * PAGE_SIZE) return(0xffff);
  w = window(WIN_USER, rp->p_map[T].mem_phys + (addr >> PAGE_SHIFT));
  return(w[(addr & (PAGE_SIZE - 1)) >> 1]);
}

PRIVATE void do_ovlcall(rp)
struct proc *rp;
{
  unsigned pc, bank, target, stub, rsp;
  struct ovl_frame *f;

  pc = rp->p_reg.pc;
  bank = cread(rp, pc);
  target = cread(rp, pc + 2);
  stub = cread(rp, pc + 4);
  if (rp->p_map[T].mem_len <= 16
	|| bank >= (rp->p_map[T].mem_len - OVL_ROOT(rp)) / OVL_WIN(rp)
	|| rp->p_odepth >= OVL_DEPTH) {
	fault_entry(rp, 2);
	return;
  }
  rsp = rp->p_reg.rsp;
  f = &rp->p_ovl[rp->p_odepth++];
  f->of_rsp = rsp;
  f->of_ret = rread(rp, rsp);
  f->of_caller = rp->p_obank;
  f->of_callee = bank;
  rwrite(rp, rsp, stub);
  if (rp->p_obank != bank) {
	rp->p_obank = bank;
	ovl_window(rp);
  }
  rp->p_reg.pc = target;
}

PRIVATE void do_ovlret(rp)
struct proc *rp;
{
  struct ovl_frame *f;

  if (rp->p_odepth == 0) {
	fault_entry(rp, 2);
	return;
  }
  f = &rp->p_ovl[--rp->p_odepth];
  if (rp->p_reg.rsp != f->of_rsp + 4) {	/* not the return of that call */
	fault_entry(rp, 2);
	return;
  }
  if (rp->p_obank != f->of_caller) {
	rp->p_obank = f->of_caller;
	ovl_window(rp);
  }
  rp->p_reg.pc = f->of_ret;
}

/* winmap(slot, page, n): the n slots of the data window from `slot` show the
 * pages `page` and on of the pool, or their own pages if page is WIN_OWN. The
 * arguments are the three words at the frame pointer, as with send(); the
 * result, 0 or an error, goes on the stack.
 */
PRIVATE void do_winmap(rp)
struct proc *rp;
{
  unsigned pfp, slot, page, n, i;

  pfp = rp->p_reg.fp;
  slot = uread(rp, pfp);
  page = uread(rp, pfp + 2);
  n = uread(rp, pfp + 4);
  if (rp->p_wn == 0 || n == 0 || slot >= rp->p_wn || n > rp->p_wn - slot
	|| (page != WIN_OWN && (page >= rp->p_plen || n > rp->p_plen - page))) {
	upush(rp, EINVAL);
	return;
  }
  for (i = 0; i < n; i++) {
	if (page == WIN_OWN) {
		rp->p_win[slot + i] = WIN_OWN;
		UMMU(SP_DATA, rp->p_wbase + slot + i) = win_page(rp, rp->p_wbase + slot + i);
	} else {
		rp->p_win[slot + i] = page + i;
		UMMU(SP_DATA, rp->p_wbase + slot + i) = rp->p_pool + page + i;
	}
  }
  upush(rp, OK);
}

/* After a longjmp to the return stack level rsp: the calls deeper than that
 * are gone, and the overlay in the window is the one of the innermost call that
 * is left.
 */
PRIVATE void ovl_prune(rp, rsp)
struct proc *rp;
unsigned rsp;
{
  unsigned bank;

  if (rp->p_map[T].mem_len <= 16) return;
  while (rp->p_odepth > 0 && rp->p_ovl[rp->p_odepth - 1].of_rsp < rsp)
	rp->p_odepth--;
  bank = rp->p_odepth > 0 ? rp->p_ovl[rp->p_odepth - 1].of_callee : 0;
  if (rp->p_obank != bank) {
	rp->p_obank = bank;
	ovl_window(rp);
  }
}

/*===========================================================================*
 *				do_kcall				     *
 *===========================================================================*/
PRIVATE void do_kcall(rp)
struct proc *rp;
{
/* kcall(code, args): a task asks for what only the system context can do.
 * The arguments are in the task's stack, which is kernel data (identity mapped).
 */
  unsigned pfp, code, args;
  struct kc_copy *kc;
  struct kc_sig *ks;
  struct kc_w *kw;

  if (!istaskp(rp)) {
	upush(rp, EPERM);
	return;
  }
  pfp = rp->p_reg.fp;
  code = uread(rp, pfp);
  args = uread(rp, pfp + 2);
  switch (code) {
  case KC_PHYS_COPY:
	kc = (struct kc_copy *) args;
	phys_copy_sys(kc->src, kc->dst, kc->n);
	break;
  case KC_UWRITE:
	kw = (struct kc_w *) args;
	kw->result = uwrite(proc_addr(kw->proc_nr), kw->addr, kw->value);
	break;
  case KC_RPUSH:
	kw = (struct kc_w *) args;
	kw->result = rpush(proc_addr(kw->proc_nr), kw->value);
	break;
  case KC_CAUSE_SIG:
	ks = (struct kc_sig *) args;
	cause_sig(ks->proc_nr, ks->sig_nr);
	break;
  case KC_REBOOT:
	reboot_sys();		/* does not return */
	break;
  }
  upush(rp, OK);
}

/*===========================================================================*
 *				do_setjmp, do_longjmp			     *
 *===========================================================================*/
/* The jump buffer, in the data space of the caller (kernel.md section 7):
 * 0 the return address of the setjmp call, 1 the PFP of its caller, 2 the RSP
 * after setjmp returns, 3 the PSP after it.
 */
PRIVATE void do_setjmp(rp)
struct proc *rp;
{
  unsigned buf = uread(rp, rp->p_reg.fp);
  unsigned *w;
  unsigned v[4];
  int i, ok = 1;

  v[0] = rread(rp, rp->p_reg.rsp);
  v[1] = rread(rp, rp->p_reg.rsp + 2);
  v[2] = rp->p_reg.rsp + 4;
  v[3] = rp->p_reg.fp;
  for (i = 0; i < 4; i++) {
	if ((w = dword(rp, buf + 2 * i)) == NULL) { ok = 0; break; }
	*w = v[i];
  }
  upush(rp, ok ? 0 : 0xffff);
}

PRIVATE void do_longjmp(rp)
struct proc *rp;
{
  unsigned buf = uread(rp, rp->p_reg.fp);
  unsigned val = uread(rp, rp->p_reg.fp + 2);
  unsigned ip, pfp, rsp, psp, *w;
  unsigned v[4];
  int i;

  for (i = 0; i < 4; i++) {
	if (buf == 0xffff || (w = dword(rp, buf + 2 * i)) == NULL) {
		upush(rp, 0xffff);
		return;
	}
	v[i] = *w;
  }
  ip = v[0];
  pfp = v[1];
  rsp = v[2];
  psp = v[3];
  /* the frame of setjmp must be alive: not below the caller of longjmp */
  if (rsp < rp->p_reg.rsp + 4 || psp == 0xffff) {
	upush(rp, 0xffff);
	return;
  }
  if (val == 0) val = 1;
  rp->p_reg.pc = ip;
  rp->p_reg.fp = pfp;
  rp->p_reg.rsp = rsp;
  rp->p_reg.sp = psp;
  ovl_prune(rp, rsp);
  (void) uwrite(rp, psp, val);
}

/*===========================================================================*
 *				idle_task				     *
 *===========================================================================*/
PUBLIC void idle_task()
{
/* The kernel runs only when something interrupts the user context, so the
 * idle process just waits.
 */
  while (TRUE) {}
}
