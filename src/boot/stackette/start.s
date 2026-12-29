! The start of the loader, the first stage of the Stackette: address 0 of the
! flash window (the reset vector).
! The CPU starts it with PSP = 0xf000, RSP = 0 and PFP = PSP, so a function can
! be called at once. The ID register is 0 after a power-up and 0xbf (TRAP 63) after a reboot
! (wreboot() of the kernel); a fault of the system context enters this
! address again, with another ID.
!
! bootc(endtext, enddata, endbss), in boot.c, maps the code pages (a copy of
! the text in the RAM: from there on the flash can be written without taking
! the code away), copies the rom and data image and clears the bss; then
! main() runs.

.sect .text
.sect .rom
.sect .data
.sect .bss
.sect .text

.define begtext
.extern endtext, enddata, endbss, _bootc, _main

begtext:
	bra start
! the signature of a loader image (the update in main.c looks for it)
	.data2 0x5453, 0x4b4c, 0x4f41, 0x3144
start:
	ld push, [0xf02e]
	sub tos, $0
	st null, pop
	skip eq
	bra other
	bra boot
! not a power-up: the kernel asked for a reboot (a TRAP 63 of the system
! context, wreboot() in klib.c) or it is a fault
other:
	ld push, [0xf02e]
	sub tos, #0xbf
	st null, pop
	skip eq
	bra fault
boot:
	ld push, #endbss
	ld push, #enddata
	ld push, #endtext
	calla _bootc
	calla _main
halt:
	bra halt

! a fault of the system context: write ! and stop (there is no reset: the
! loader does not take the faults)
fault:
	ld push, $33
	st [0xf000], pop
	bra halt
