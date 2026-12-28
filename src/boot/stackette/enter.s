! enter(): the kernel image is in the RAM from the page image_page. Its page 0
! becomes the code page 0, and the kernel starts at address 0 as it does after
! a reset. This code must not be in the code page 0, which is the one that
! is replaced: the padding puts it into the next page.

.sect .text
.define _enter
.extern _image_page

.space 4096

_enter:
	ld push, [_image_page]
	st [0xf100], pop
	ld push, [0xf100]
	st null, pop
	jmp 0
