/* A stand-in for the kernel, for test_loader.py: the real kernel's start code
 * and boot.c, and a kmain that says where the image is. */

#include "loader.h"

extern unsigned image_page, table_page, text_end;
unsigned xm_why, xm_at, xm_no;	/* uart.c wants them */

int kmain()
{
  timer_init();
  puts("\nStackette: Minix boot\n");
  puts("image ");
  put_hex(image_page, 4);
  puts(" table ");
  put_dec(table_page);
  puts(" code ");
  put_hex(*SMMU, 4);
  puts("\n");
  for (;;) {}
}
