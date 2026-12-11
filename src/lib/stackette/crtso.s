! The start of a process: the stack holds argc, then the argv array, a NULL,
! the environment (the image that exec builds), and PFP = PSP at the first
! word. main(argc, argv, envp) takes its arguments with argc on top.

.sect .text
.sect .rom
.sect .data
.sect .bss
.sect .text

.define crtso, begtext, __penviron
.extern _main, _exit, __penvp, _environ, __initenv

begtext:
crtso:
	! environ is ours when it still holds the magic number: then it is the
	! variable that gets the environment.
	ld push, [_environ]
	cmp.pop #21331
	skip eq
	bra notours
	ld push, #_environ
	st [__penviron], pop
notours:
	ld push, [pfp+0]
	add.tos tos
	add.tos $2
	lea push, [pfp+2]
	add.nos tos
	ld push, nos
	ld push, [__penviron]
	st mbp, pop
	ld push, $0
	st midx, pop
	st [mbp+midx], pop
	calla __initenv
	ld push, [pfp+0]
	calla _main
	calla _exit
crtso_halt:
	bra crtso_halt

! Address 0 must not belong to an object: a NULL pointer would compare equal
! to it and a NULL dereference would silently read or write it. The linker
! puts .rom first and crtso.o first, so this word is at address 0.
.sect .rom
nullpad:
	.data2 0
.sect .data
__penviron:
	.data2 __penvp
.sect .bss
.comm __penvp, 2
