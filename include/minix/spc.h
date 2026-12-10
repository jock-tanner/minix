/* Library functions for programs with a stack space of their own (A_SEPSTK):
 * the pointers marked _s are in the stack space (see ADDRSPACE.md).
 */
#ifndef _MINIX_SPC_H
#define _MINIX_SPC_H

#include <sys/types.h>

struct stat;

int _sendrec_s(int _src_dest, message __stack *_m_ptr);
int _syscall_s(int _who, int _syscallnr, message __stack *_msgptr);
ssize_t read_s(int _fd, void __stack *_buf, size_t _n);
ssize_t write_s(int _fd, const void __stack *_buf, size_t _n);
int fstat_s(int _fd, struct stat __stack *_buf);
int stat_s(const char *_name, struct stat __stack *_buf);

#endif
