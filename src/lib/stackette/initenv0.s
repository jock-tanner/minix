! __initenv for the processes that have no stack space of their own: their
! environment is in the data space already (see initenv.c).
.sect .text
.define __initenv
__initenv:
	retn $0
