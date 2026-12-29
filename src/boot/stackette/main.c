#include "loader.h"

/* The first stage of the Stackette: a menu on the serial port. */

#define VERSION	"0.1"
#define SIGNATURE	"STLKAOD1"	/* the words 0x5453 0x4b4c 0x4f41 0x3144 of start.s */

static void xmodem_error(r)
int r;
{
  unsigned i;

  puts(r == XM_CANCEL ? "\nCancelled.\n" :
	r == XM_BIG ? "\nToo big: 1 MiB at most.\n" : "\nTransfer failed.\n");
  if (r == XM_FAIL) {
	/* why: 1 header timeout, 2 data timeout at byte xm_at, 3 CRC byte
	 * timeout, 4 block number check, 5 CRC (ours is xm_at) */
	puts("Last bad block: reason ");
	put_dec(xm_why);
	puts(" at ");
	put_dec(xm_at);
	puts(", number ");
	put_dec(xm_no);
	puts(", framing errors in it ");
	put_dec(xm_frm);
	puts("\nCRC received ");
	put_hex(xm_rcrc, 4);
	puts(" computed ");
	put_hex(xm_at, 4);
	puts("\nFirst bytes: ");
	for (i = 0; i < 16; i++) {
		put_hex(xm_blk[i], 2);
		putc(' ');
	}
	puts("\nTotal: overruns ");
	put_dec(rx_overruns);
	puts(", framing errors ");
	put_dec(rx_framing);
	puts("\n");
  }
}

/* after a good transfer: a word on the blocks that had to be sent again */
static void retries()
{
  if (rx_overruns) {
	puts("First overrun: stage ");
	put_dec(ovr_why);
	puts(", byte ");
	put_dec(ovr_at);
	puts(", block ");
	put_dec(ovr_no);
	puts(" (the block number is that of the block under way, 0 before its header)\n");
  }
  puts("Time from the last byte of a block to its ACK: block 1 ");
  put_dec(xm_ack1);
  puts(" ms, the longest ");
  put_dec(xm_ackmax);
  puts(" ms\n");
  if (xm_early) {
	puts("Data from the sender before the ACK of a block: ");
	put_dec(xm_early);
	puts(" times, the first after block ");
	put_dec(xm_early_no);
	puts("\n");
  }
  if (xm_retries == 0) return;
  puts("Blocks sent again: ");
  put_dec(xm_retries);
  puts(", the first was ");
  put_dec(xm_first);
  puts(" (reason ");
  put_dec(xm_why);
  puts(" at ");
  put_dec(xm_at);
  puts(", framing errors in it ");
  put_dec(xm_frm);
  puts(", overruns so far ");
  put_dec(rx_overruns);
  puts(")\n");
}

static int confirm(what)
char *what;
{
  int c;

  puts(what);
  puts(" Type YES to go on: ");
  if ((c = getc_wait()) != 'Y') goto no;
  putc(c);
  if ((c = getc_wait()) != 'E') goto no;
  putc(c);
  if ((c = getc_wait()) != 'S') goto no;
  putc(c);
  puts("\n");
  return 1;
no:
  puts("\nNot done.\n");
  return 0;
}

static void report(r)
int r;
{
  if (r == 0) {
	puts("\nWritten and verified.\n");
	return;
  }
  puts("\nFAILED (");
  put_dec(-r);
  puts(r == -1 ? ": erase" : r == -2 ? ": program" : ": verify");
  puts("). The flash is not good now: do it again, or use the JTAG.\n");
}

/* The configuration device wants every byte of the configuration with its
 * bits in the reverse order of the .rpd file that Quartus makes (the FPGA
 * reads the least significant bit first). */
static void reverse_bits(units)
unsigned units;
{
  unsigned char rev[256];
  unsigned char *p;
  unsigned i, n, page, k;

  for (i = 0; i < 256; i++) {
	n = 0;
	for (k = 0; k < 8; k++) n |= ((i >> k) & 1) << (7 - k);
	rev[i] = n;
  }
  for (page = 0; page * UNITS_PAGE < units; page++) {
	p = ram_map(page);
	for (i = 0; i < PAGE_BYTES; i++) {
		*p = rev[*p];
		p++;
	}
  }
}

/* The FPGA configuration (the raw programming data, .rpd), at the start of the chip. */
static void do_config()
{
  int units;
  unsigned bytes_k;

  puts("Send the FPGA configuration (.rpd) with XMODEM-CRC...\n");
  units = xmodem_recv(BUF_PAGES * UNITS_PAGE);
  if (units < 0) {
	xmodem_error(units);
	return;
  }
  bytes_k = (units + 7) / 8;
  puts("\nReceived ");
  put_dec(bytes_k);
  puts(" KiB.\n");
  retries();
  if (units == 0) return;
  if (fl_check()) {
	puts("The flash is not an EPCS64.\n");
	return;
  }
  if (!confirm("The configuration in the flash will be replaced.")) return;
  reverse_bits(units);
  fl_unprotect();
  report(fl_write(0, units));
}

/* The loader itself, at the start of the window. */
static void do_update()
{
  int units;
  unsigned char *new;
  unsigned i;

  puts("Send the new loader (flash image) with XMODEM-CRC...\n");
  units = xmodem_recv(BUF_PAGES * UNITS_PAGE);
  if (units < 0) {
	xmodem_error(units);
	return;
  }
  puts("\nReceived ");
  put_dec((units + 7) / 8);
  puts(" KiB.\n");
  retries();
  if (units == 0) return;
  if (fl_check()) {
	puts("The flash is not an EPCS64.\n");
	return;
  }
  /* a loader image has the signature after its first instruction (start.s) */
  new = ram_map(0);
  for (i = 0; i < 8; i++) {
	if (new[2 + i] != (unsigned char) SIGNATURE[i]) {
		puts("This is not a loader image (no signature).\n");
		return;
	}
  }
  if (!confirm("The loader will be replaced; a failure needs the JTAG.")) return;
  fl_unprotect();
  report(fl_write(WINDOW_SECTOR, units));
}

int main()
{
  int c;

  timer_init();
  for (;;) {
	puts("\nStackette loader " VERSION "\n");
	puts("  1  boot Minix from the CF card\n");
	puts("  2  receive the FPGA configuration (XMODEM)\n");
	puts("  3  receive a new loader (XMODEM)\n");
	puts("> ");
	c = getc_wait();
	putc(c);
	puts("\n");
	switch (c) {
	case '1':
		boot_cf();
		break;
	case '2':
		do_config();
		break;
	case '3':
		do_update();
		break;
	}
  }
}
